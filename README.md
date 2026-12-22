# PoE 2 Mobalytics

A lightweight Omarchy desktop app wrapping [mobalytics.gg/poe-2](https://mobalytics.gg/poe-2) in a Qt Quick + Qt WebEngine window that follows your system theme, light/dark mode, Hyprland window rounding, font size, and language live.

## Features

- Persistent WebEngine profile (cookies, sessions, and local storage live under `~/.local/share/poe2-mobalytics/webengine`).
- Live Omarchy theme sync: palette, light/dark mode, Hyprland `decoration:rounding`, and `[font] base-size`.
- Minimal scoped scrollbar and `color-scheme` CSS bridge for `mobalytics.gg` (skips challenge pages and leaves item rarity colors untouched; toggleable with `Ctrl+Shift+T`).
- Bookmarks drawer saved atomically with `QSaveFile`, inline find-in-page bar, zoom controls, and zen/fullscreen modes.
- Full English, Danish, and Arabic (RTL) translations following `~/.config/omarchy/language`.

## Shortcuts

| Keys | Action |
|------|--------|
| `Ctrl+L` | Focus address bar |
| `Ctrl+R` / `F5` | Reload or stop |
| `Alt+Left` / `Alt+Right` | Back or forward |
| `Alt+Home` | Go to PoE 2 Home |
| `Ctrl+F` | Find in page |
| `Ctrl+D` | Bookmark or remove current page |
| `Ctrl+Shift+B` | Show or hide bookmarks |
| `Ctrl+B` | Show or hide toolbar |
| `Ctrl++` / `Ctrl+-` / `Ctrl+0` | Zoom in, out, or reset |
| `Ctrl+Shift+T` | Toggle system theme sync |
| `Ctrl+Shift+C` | Copy current URL |
| `Ctrl+Shift+O` | Open in default browser |
| `F11` | Toggle fullscreen |
| `F1` / `Ctrl+?` | Show or hide the shortcuts |
| `Escape` | Close overlay, exit find/fullscreen, or return focus to page |
| `Ctrl+Q` / `Ctrl+W` | Quit |

## Build & Test

```bash
bin/build
bin/test
cmake --install build --prefix ~/.local
```

Set `POE2_NO_WEBENGINE=1` to inspect the native chrome without starting Chromium.
