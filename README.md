# Cpp-HTML-Content-Replacer

[[日本語]](README_ja.md)

A fast, simple C++ tool to replace content between markers in HTML files using template files. Designed for static site generation and batch HTML updates.

## Features

- Replaces content between custom markers in all HTML files in the current directory (recursively)
- Uses template files for each section (head, header, navmenu, footer)
- Backs up all original files/directories to an `old/` folder before modification
- Supports UTF-8 (non-BOM) validation for safety

## Usage

```bash
./Cpp-HTML-Content-Replacer [options]
```

### Options

```text
-h, --help                  Show help message and exit
-v, --version               Show application version and exit
-y, --yes                   Skip confirmation prompt
-nb --no-before-newline     Do NOT add newline before the replaced content
-na, --no-after-newline     Do NOT add newline after the replaced content
-nc, --no-file-check        Skip UTF-8 & non-BOM validation for speed (use only if you are sure the files are valid)
```

## How It Works

1. Loads template files from the `templates/` directory (`head.html`, `header.html`, `navmenu.html`, `footer.html`).
2. Backs up all files and folders (except `old/`) to the `old/` directory.
3. Recursively processes all `.html`/`.htm` files in the backup, replacing content between markers with the corresponding template content.
4. Writes updated files back to the original location.

## Markers

The following markers are supported:

- `<!-- BEGIN HEAD MARKER -->` ... `<!-- END HEAD MARKER -->`
- `<!-- BEGIN TEMPLATE MARKER -->` ... `<!-- END TEMPLATE MARKER -->`
- `<!-- BEGIN NAVMENU MARKER -->` ... `<!-- END NAVMENU MARKER -->`
- `<!-- BEGIN FOOTER MARKER -->` ... `<!-- END FOOTER MARKER -->`

## Requirements

- C++17 compatible compiler (tested with clang-cl)

## Building and customming

Building example:

```powershell
clang-cl ^
    /O2 /Ob3 /Gy /Gw ^
    /arch:AVX2 ^
    /DNDEBUG ^
    /std:c++17 ^
    /GR /EHsc ^
    /link /OPT:REF /OPT:ICF ^
    replacer.cpp ^
    /Fe:replacer.exe
```

```bash
clang++ -O3 -march=native -DNDEBUG \
    -std=c++17 -fPIC -flto \
    replacer.cpp /
    -o replacer
```

Customming:

- Replace `MARKERS` and `TEMPLATE_FILES` in replacer.cpp

## Notes

- All original files are backed up to `old/` before any changes.
- Only files with `.html` or `.htm` extensions are processed.
- Template files must exist in the `templates/` directory.
