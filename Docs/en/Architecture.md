# Source layout

English · [한국어](../ko/Architecture.md)

```text
CStar/
├── CStar.c          SDL setup and main event loop
├── Assets/          Fonts, SVGs, and icon mappings
├── Include/         Module headers
└── Source/
    ├── Config/      Settings loading and persistence
    ├── Graphics/    Fonts, system font catalog, and SVG textures
    └── UI/
        ├── Components/      Button, Checkbox, Dropdown, TextInput, Scrollbar
        ├── Explorer.c       Directory tree and read-only text preview
        ├── Layout.c         Main window layout and menu
        ├── Modal.c          In-window confirmation dialog
        ├── SettingsWindow.c Settings UI and applying changes
        ├── Splitter.c       Sidebar resizing
        └── SubWindow.c      Secondary SDL window and renderer lifecycle
Common/                      Shared C types
Makefiles/                   Platform build rules
Scripts/                     Build and run entry points
```

The main loop waits for SDL events while idle and groups pending input and window events before redrawing. A short timed wait drives the dialog animation while it is active.

The Explorer reads a directory when it is expanded and renders the visible rows. SVG textures are rasterized at the requested size on demand and reused. The settings font list rasterizes only the five visible entries in their own fonts and releases them when the visible range changes.
