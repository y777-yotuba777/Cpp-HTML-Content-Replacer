
# Cpp-HTML-Content-Replacer

[[English]](README.md)

C++で作られた、高速、シンプルなHTMLマーカー置換ツールです。テンプレートファイルを使い、静的サイトのHTMLを一括で更新できます。

## 特徴

- 指定したマーカーで囲まれた部分を、テンプレートファイルの内容で一括置換
- 現在のディレクトリ下の全HTMLファイルを再帰的に処理
- 変更前の全ファイル・ディレクトリを `old/` フォルダに自動バックアップ
- UTF-8（BOMなし）チェックによる安全なファイル処理

## 使い方

```bash
./Cpp-HTML-Content-Replacer [options]
```

### オプション一覧

```text
-h, --help                  ヘルプを表示して終了
-v, --version               バージョン情報を表示して終了
-y, --yes                   確認プロンプトをスキップ
-nb, --no-before-newline    テンプレート挿入前の改行を省略
-na, --no-after-newline     テンプレート挿入後の改行を省略
-nc, --no-file-check        UTF-8/BOMチェックを省略（自己責任で高速化）
```

## 動作概要

1. `templates/` ディレクトリからテンプレート（`head.html`, `header.html`, `navmenu.html`, `footer.html`）を読み込み
2. すべてのファイル・フォルダ（`old/`を除く）を `old/` ディレクトリにバックアップ
3. バックアップ内の `.html`/`.htm` ファイルを再帰的に処理し、マーカー間をテンプレート内容で置換
4. 変換後のファイルを元の場所に上書き保存

## サポートされるマーカー

- `<!-- BEGIN HEAD MARKER -->` ... `<!-- END HEAD MARKER -->`
- `<!-- BEGIN TEMPLATE MARKER -->` ... `<!-- END TEMPLATE MARKER -->`
- `<!-- BEGIN NAVMENU MARKER -->` ... `<!-- END NAVMENU MARKER -->`
- `<!-- BEGIN FOOTER MARKER -->` ... `<!-- END FOOTER MARKER -->`

## 必要環境

- C++17対応コンパイラ（clang-clで動作確認済み）

## ビルド・カスタマイズ

ビルド例：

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

カスタマイズ：

- replacer.cpp 内の `MARKERS` および `TEMPLATE_FILES` を編集してください

## 注意事項

- すべての元ファイルは `old/` にバックアップされます
- `.html`/`.htm` 拡張子のみ処理対象です
- テンプレートファイルは `templates/` ディレクトリに配置してください
