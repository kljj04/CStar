# CStar

English · [한국어](README.ko.md)

CStar is an early-stage IDE for C development, written in C. It uses SDL3 and OpenGL for its interface and currently lets you browse a project and read its source files.

## Current features

- Open a project folder, expand its directory tree, and preview text files.
- Show file and folder icons based on names and extensions.
- Choose a system font and adjust Explorer icon size in a separate settings window.
- See inline IME composition in the font preview field.

The file preview is read-only and supports text files up to 2 MiB. Editing and saving files are not implemented yet.

## Run on Linux

Install Bash, GNU Make, Clang with C23 support, LLD, pkg-config, CPM, and the development packages for SDL3, SDL3_ttf, SDL3_image, and Fontconfig. See the [build guide](Docs/en/Build.md) for package names and available commands.

From the repository root:

```bash
cpm install
./Scripts/Run.sh -r
```

Use **Open Folder…** or **Ctrl+O** to open a project. Select a file in the Explorer to preview it. Open Settings from the menu in the top right corner or with **Ctrl+Alt+S**.

## Documentation

- [Build and run](Docs/en/Build.md)
- [Settings and icon mappings](Docs/en/Settings.md)
- [Source layout](Docs/en/Architecture.md)
