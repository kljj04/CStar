# Settings and icon mappings

English · [한국어](../ko/Settings.md)

Open Settings from the menu in the top right corner or with **Ctrl+Alt+S**. Under **Appearance**, you can preview a UI font or change the Explorer icon size. **OK** saves and closes the window, **Apply** saves and leaves it open, and **Cancel** restores the last saved values.

## Settings file

| Environment | Path |
| --- | --- |
| Linux | `$XDG_CONFIG_HOME/CStar/Settings.json` |
| Linux without an XDG configuration directory | `~/.config/CStar/Settings.json` |
| Windows | `%APPDATA%\CStar\Settings.json` |

Example:

```json
{
    "Width": 1280,
    "Height": 800,
    "VSync": true,
    "IconSize": 20
}
```

- `Width` and `Height` set the initial window size.
- `VSync` requests vertical sync for the main window.
- `IconSize` sets Explorer file and folder icons to a size from **12 to 26 px**.
- `FontPath` and `FontFace` store the selected font file and its face index. The settings window writes these fields.

JetBrains PretendardMono NF Compact is the default UI font, with Pretendard as a glyph fallback. Explorer arrows and checkbox marks use a fixed Nerd Font face.

## Explorer icons

[CStar/Assets/Icons/Icons.json](../../CStar/Assets/Icons/Icons.json) contains the mappings. SVG paths are relative to `CStar/Assets/Icons/`.

- `Files` maps complete file names such as `Makefile` and takes priority over extensions.
- `Extensions` maps extensions. Compound suffixes such as `test.ts` are checked before shorter ones.
- `Folders` maps directory names. Point `Closed` and `Open` to the same SVG to use one image in both states.
- `Defaults` supplies icons for unmatched entries.

Restart CStar after editing the mapping file. The [original license](../../CStar/Assets/Icons/Associations-LICENSE.txt) is included for imported Atom Material Icons association data.
