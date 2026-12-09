# Clang-Format Setup Guide

This guide explains how to configure and use `clang-format` with either VS Code extensions or the command line.

## 1) Install clang-format (CLI)

Install `clang-format` using your platform package manager.

### macOS (Homebrew)

```bash
brew install clang-format
```

### Ubuntu/Debian

```bash
sudo apt update
sudo apt install clang-format
```

### Fedora

```bash
sudo dnf install clang-tools-extra
```

### Windows (winget)

```powershell
winget install LLVM.LLVM
```

Verify installation:

```bash
clang-format --version
```

## 2) Create a .clang-format file

Add a `.clang-format` file at the repository root so everyone uses the same style.

Minimal example:

```yaml
BasedOnStyle: LLVM
IndentWidth: 2
ColumnLimit: 100
```

Generate a full baseline file if desired:

```bash
clang-format -style=llvm -dump-config > .clang-format
```

## 3) Configure VS Code (plugin workflow)

Recommended extension:

- Microsoft C/C++ (`ms-vscode.cpptools`)

Optional workspace settings in `.vscode/settings.json`:

```json
{
  "editor.defaultFormatter": "ms-vscode.cpptools",
  "editor.formatOnSave": true,
  "C_Cpp.formatting": "clangFormat",
  "C_Cpp.clang_format_style": "file",
  "clang-format.executable": "/absolute/path/to/clang-format",
  "C_Cpp.clang_format_path": "/absolute/path/to/clang-format"
}
```

Notes:

- `C_Cpp.clang_format_style: file` tells VS Code to use your repository `.clang-format`.
- `clang-format.executable` and `C_Cpp.clang_format_path` are optional when `clang-format` is already on `PATH`.
- If formatting does not behave as expected, verify there is no conflicting formatter override in workspace or user settings.

## 4) Format code from VS Code

- Format Document: `Shift+Alt+F` (Windows/Linux), `Shift+Option+F` (macOS)
- Format Selection: command palette -> `Format Selection`

## 5) Format code from CLI

Format one file in place:

```bash
clang-format -i path/to/file.cpp
```

Preview without changing files:

```bash
clang-format --dry-run --Werror path/to/file.cpp
```

Format multiple files (example):

```bash
find . \( -name "*.c" -o -name "*.cc" -o -name "*.cpp" -o -name "*.h" -o -name "*.hpp" \) -print0 | xargs -0 clang-format -i
```

## 6) Optional: CI enforcement

To fail CI when formatting is needed, run `--dry-run --Werror` on all targeted source files.

## References

- ClangFormat docs: <https://clang.llvm.org/docs/ClangFormat.html>
- VS Code C/C++ docs: <https://code.visualstudio.com/docs/cpp/cpp-ide>