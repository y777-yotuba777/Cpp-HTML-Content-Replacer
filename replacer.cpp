#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#define APP_VERSION "0.2.0"

namespace fs = std::filesystem;
using std::cerr;
using std::cout;
using std::endl;
using std::flush;
using std::string;
using std::string_view;

//===================================//
//=    Cpp-HTML-Content-Replacer    =//
//=                 Version: 0.2.0  =//
//=                                 =//
//=  Coding assisted by             =//
//=     Qwen, Copilot, ClangFormat  =//
//====================================//

void showHelp(const string& prog_name) {
    cout
        << "Overview: Replace between markers in HTML files" << '\n'
        << '\n'
        << "Usage: " << prog_name << " [options]" << '\n'
        << '\n'
        << "Options:" << '\n'
        << "    -h, --help                  Show this help message and exit" << '\n'
        << "    -v, --version               Show application version and exit" << '\n'
        << "    -y, --yes                   Skip confirmation prompt" << '\n'
        << "    -nb, --no-before-newline    Do NOT add newline before template content" << '\n'
        << "    -na, --no-after-newline     Do NOT add newline after template content" << '\n'
        << "    -nc, --no-file-check        Skip UTF-8 & non-BOM validation for speed (use only if you are sure the files are valid)" << endl;
}

void showVersion() {
    cout << "Cpp-HTML-Content-Replacer Version: " << APP_VERSION << endl;
}

struct Options {
        bool no_confirm = false;
        bool no_before_newline = false;
        bool no_after_newline = false;
        bool no_file_check = false;
};

Options parseArguments(int argc, char* argv[]) {
    Options opts;
    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            showHelp(argv[0]);
            std::exit(EXIT_SUCCESS);
        } else if (arg == "-v" || arg == "--version") {
            showVersion();
            std::exit(EXIT_SUCCESS);
        } else if (arg == "-y" || arg == "--yes") {
            opts.no_confirm = true;
        } else if (arg == "-nb" || arg == "--no-before-newline") {
            opts.no_before_newline = true;
        } else if (arg == "-na" || arg == "--no-after-newline") {
            opts.no_after_newline = true;
        } else if (arg == "-nc" || arg == "--no-file-check") {
            opts.no_file_check = true;
        } else {
            cerr << "[ERROR] Unknown option: " << arg << '\n';
            showHelp(argv[0]);
            std::exit(EXIT_FAILURE);
        }
    }
    return opts;
}

// Check UTF-8 and non-BOM
bool isValidFile(string_view bytes) {
    // Check non-BOM
    if (bytes.size() >= 3 && static_cast<unsigned char>(bytes[0]) == 0xEF && static_cast<unsigned char>(bytes[1]) == 0xBB && static_cast<unsigned char>(bytes[2]) == 0xBF) {
        return false;
    }

    // Check UTF-8
    size_t i = 0;
    while (i < bytes.size()) {
        unsigned char c = bytes[i];
        size_t char_len;

        if ((c & 0x80) == 0x00) {
            char_len = 1;
        } else if ((c & 0xE0) == 0xC0) {
            char_len = 2;
        } else if ((c & 0xF0) == 0xE0) {
            char_len = 3;
        } else if ((c & 0xF8) == 0xF0) {
            char_len = 4;
        } else {
            return false;
        }

        if (i + char_len > bytes.size()) {
            return false;
        }

        for (size_t j = 1; j < char_len; ++j) {
            if ((static_cast<unsigned char>(bytes[i + j]) & 0xC0) != 0x80) {
                return false;
            }
        }

        uint32_t cp;
        if (char_len == 1) {
            cp = c;
        } else if (char_len == 2) {
            cp = ((c & 0x1F) << 6) | (bytes[i + 1] & 0x3F);
            if (cp < 0x80)
                return false;
        } else if (char_len == 3) {
            cp = ((c & 0x0F) << 12) | ((bytes[i + 1] & 0x3F) << 6) | (bytes[i + 2] & 0x3F);
            if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF))
                return false;
        } else {
            cp = ((c & 0x07) << 18) | ((bytes[i + 1] & 0x3F) << 12) | ((bytes[i + 2] & 0x3F) << 6) | (bytes[i + 3] & 0x3F);
            if (cp < 0x10000 || cp > 0x10FFFF)
                return false;
        }

        i += char_len;
    }
    return true;
}

// Pre-allocation to read entire file efficiently
string readFile(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot open file: " + path.string());
    }

    file.seekg(0, std::ios::end);
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    string content;
    content.reserve(static_cast<size_t>(size));
    content.assign(
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>());
    return content;
}

// Case-insensitive extension check
bool hasHTMLExtension(const fs::path& path) {
    auto ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
        [](unsigned char c) { return std::tolower(c); });
    return ext == ".html" || ext == ".htm";
}

int main(int argc, char* argv[]) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    Options opts = parseArguments(argc, argv);
    bool no_before_newline = opts.no_before_newline;
    bool no_after_newline = opts.no_after_newline;
    bool no_file_check = opts.no_file_check;
    bool no_confirm = opts.no_confirm;

    if (!no_confirm) {
        cout << "This will overwrite HTML files in the current directory." << '\n'
             << "Backups will be stored in the 'old/' directory." << '\n'
             << "Do you want to continue? (y/n): " << flush;
        string response;
        std::getline(std::cin, response);
        if (response == "n" || response == "N") {
            cout << "Operation cancelled by user." << endl;
            return EXIT_SUCCESS;
        } else if (response != "y" && response != "Y") {
            cout << "Invalid response. Operation cancelled." << endl;
            return EXIT_FAILURE;
        }
    }

    auto startTime = std::chrono::steady_clock::now();
    cout << "Starting static site build..." << '\n';

    // Config paths
    fs::path ROOT = fs::current_path();
    fs::path TEMPLATES_DIR = ROOT / "templates";
    fs::path OLD_DIR = ROOT / "old";

    // Marker defining
    const std::map<string, std::pair<string, string>> MARKERS = {
        { "head", { "<!-- BEGIN HEAD MARKER -->", "<!-- END HEAD MARKER -->" } },
        { "header", { "<!-- BEGIN TEMPLATE MARKER -->", "<!-- END TEMPLATE MARKER -->" } },
        { "navmenu", { "<!-- BEGIN NAVMENU MARKER -->", "<!-- END NAVMENU MARKER -->" } },
        { "footer", { "<!-- BEGIN FOOTER MARKER -->", "<!-- END FOOTER MARKER -->" } }
    };

    // Template file paths
    const std::map<string, fs::path> TEMPLATE_FILES = {
        { "head", TEMPLATES_DIR / "head.html" },
        { "header", TEMPLATES_DIR / "header.html" },
        { "navmenu", TEMPLATES_DIR / "navmenu.html" },
        { "footer", TEMPLATES_DIR / "footer.html" }
    };

    // Quick marker list for early skipping
    std::vector<string> QUICK_CHECK_MARKERS;
    for (const auto& [_, markers] : MARKERS) {
        QUICK_CHECK_MARKERS.push_back(markers.first);
        QUICK_CHECK_MARKERS.push_back(markers.second);
    }

    // Load templates with checking UTF-8 and non-BOM
    std::map<string, string> templates;
    for (const auto& [key, path] : TEMPLATE_FILES) {
        if (!fs::exists(path)) {
            cerr << "[ERROR] Missing template: " << path.string() << '\n';
            return EXIT_FAILURE;
        }

        try {
            string bytes = readFile(path);
            if (!no_file_check && !isValidFile(bytes)) {
                cerr << "[ERROR] Invalid encoding (non-UTF-8 or BOM): " << path.string() << '\n';
                return EXIT_FAILURE;
            }
            templates[key] = std::move(bytes);
        } catch (const std::exception& e) {
            cerr << "[ERROR] " << e.what() << ": " << path.string() << '\n';
            return EXIT_FAILURE;
        }
    }
    cout << "Templates loaded" << '\n';

    // Initialize old/ directory
    if (fs::exists(OLD_DIR)) {
        fs::remove_all(OLD_DIR);
    }
    if (!fs::create_directory(OLD_DIR)) {
        cerr << "[ERROR] Failed to create directory: " << OLD_DIR.string() << '\n';
        return EXIT_FAILURE;
    }
    cout << "Cleaned old/ directory" << '\n';

    // Backup all items (except old/)
    for (const auto& entry : fs::directory_iterator(ROOT)) {
        if (entry.path().filename() == OLD_DIR.filename())
            continue;

        fs::path dest = OLD_DIR / entry.path().filename();
        try {
            if (fs::is_directory(entry)) {
                fs::copy(entry, dest, fs::copy_options::recursive);
                cout << "Backed up dir: " << entry.path().filename().string() << "/" << '\n';
            } else {
                fs::copy_file(entry, dest, fs::copy_options::overwrite_existing);
                cout << "Backed up file: " << entry.path().filename().string() << '\n';
            }
        } catch (const fs::filesystem_error& e) {
            cerr << "[ERROR] Backup failed: " << entry.path().string()
                 << ": " << e.what() << '\n';
            return EXIT_FAILURE;
        }
    }

    // Template replacement configuration
    struct TemplateReplacement {
            string startMarker;
            string endMarker;
            string templateContent;
    };

    std::vector<TemplateReplacement> replacements;
    for (const auto& [section, markers] : MARKERS) {
        const auto& [start, end] = markers;
        replacements.push_back({ start, end, templates[section] });
    }

    // Process HTML files
    int processedCount = 0;
    int totalHTML = 0;

    for (const auto& entry : fs::recursive_directory_iterator(OLD_DIR)) {
        if (!fs::is_regular_file(entry))
            continue;
        if (!hasHTMLExtension(entry.path()))
            continue;

        totalHTML++;
        fs::path rel_path = fs::relative(entry.path(), OLD_DIR);
        fs::path target_path = ROOT / rel_path;

        string content;
        try {
            content = readFile(entry.path());
            if (!no_file_check && !isValidFile(content)) {
                cerr << "[ERROR] Invalid encoding in: " << entry.path().string() << '\n';
                return EXIT_FAILURE;
            }
        } catch (const std::exception& e) {
            cerr << "[ERROR] " << e.what() << ": " << entry.path().string() << '\n';
            return EXIT_FAILURE;
        }

        string original_content = content;

        // Skip files which don't have any markers
        bool hasMarker = false;
        for (const auto& m : QUICK_CHECK_MARKERS) {
            if (content.find(m) != string::npos) {
                hasMarker = true;
                break;
            }
        }
        if (!hasMarker)
            continue;

        // Replacing markers
        string new_content;
        size_t pos = 0;
        bool modified = false;

        while (pos < content.size()) {
            // Find nearest starting marker
            size_t nearest_start = string::npos;
            size_t matched_idx = string::npos;

            for (size_t i = 0; i < replacements.size(); ++i) {
                const auto& rep = replacements[i];
                size_t found = content.find(rep.startMarker, pos);
                if (found != string::npos && (nearest_start == string::npos || found < nearest_start)) {
                    nearest_start = found;
                    matched_idx = i;
                }
            }

            if (nearest_start == string::npos) {
                new_content.append(content, pos, string::npos);
                break;
            }

            // Append content before marker
            new_content.append(content, pos, nearest_start - pos);

            const auto& rep = replacements[matched_idx];
            size_t start_pos = nearest_start;
            size_t end_pos = content.find(rep.endMarker, start_pos + rep.startMarker.length());

            if (end_pos == string::npos) {
                // If incomplete block, keep original content
                new_content.append(content, start_pos, string::npos);
                break;
            }

            // Replace block with template content
            if (no_before_newline && no_after_newline) {
                new_content += rep.startMarker + rep.templateContent + rep.endMarker;
            } else if (no_after_newline) {
                new_content += rep.startMarker + '\n' + rep.templateContent + rep.endMarker;
            } else if (no_before_newline) {
                new_content += rep.startMarker + rep.templateContent + '\n' + rep.endMarker;
            } else {
                new_content += rep.startMarker + '\n' + rep.templateContent + '\n' + rep.endMarker;
            }
            modified = true;

            // Move position past the end marker
            pos = end_pos + rep.endMarker.length();
        }

        if (modified && new_content != original_content) {
            fs::create_directories(target_path.parent_path());
            std::ofstream out_file(target_path, std::ios::binary);
            if (!out_file) {
                cerr << "[ERROR] Cannot write: " << target_path.string() << '\n';
                return EXIT_FAILURE;
            }
            out_file.write(new_content.data(), static_cast<std::streamsize>(new_content.size()));
            processedCount++;
            cout << "Updated: " << rel_path.string() << '\n';
        }
    }

    double elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::steady_clock::now() - startTime)
                         .count()
        / 1000.0;

    size_t size = 0;
    for (const auto& e : fs::directory_iterator(ROOT)) {
        if (e.path().filename() == OLD_DIR.filename()) {
            continue;
        }
        ++size;
    }

    cout
        << '\n'
        << "Build completed in " << elapsed << " s." << '\n'
        << "Processed: " << processedCount << " / " << totalHTML << " HTML files" << '\n'
        << "Backups: " << size << " items in old/" << endl;

    return EXIT_SUCCESS;
}