# PoE 2 Mobalytics

A lightweight, keyboard-first Omarchy desktop app wrapping [mobalytics.gg/poe-2](https://mobalytics.gg/poe-2) in a native C++ / Qt Quick + Qt WebEngine window that follows your system's look, feel, and language live.

![PoE 2 Mobalytics](preview.png)

## Features

- **Native Omarchy integration** — Follows `~/.local/state/omarchy/current/theme/colors.toml` (palette and light/dark mode), Hyprland's `decoration:rounding`, and `[font] base-size` from `~/.config/omarchy/shell.toml` live via file watchers and Hyprland's `configreloaded` socket event (no polling).
- **Persistent browser session** — Uses a dedicated disk-backed `QQuickWebEngineProfile` so logins, cookies, and local storage persist between launches under `~/.local/share/poe2-mobalytics/webengine`.
- **Built-in ad blocker** — Network-level `QWebEngineUrlRequestInterceptor` blocks major ad and header-bidding domains plus a cautious cosmetic pass that collapses empty `ADVERTISEMENT` rails/banners (skips Cloudflare checks and never blocks `mobalytics.gg` or sign-in hosts; toggle anytime with `Ctrl+Shift+A`).
- **Subtle site theming** — Syncs `QStyleHints::setColorScheme` and injects a minimal, scoped scrollbar and `color-scheme` CSS bridge on `mobalytics.gg`. Skips Cloudflare challenge pages and leaves item rarity colors untouched. Toggle anytime with `Ctrl+Shift+T`.
- **Fast navigation & tools** — Framed address bar (strictly validated `http`/`https` only), inline find-in-page bar, slide-over bookmarks drawer saved atomically with `QSaveFile`, zoom controls (`50%`–`200%`), error overlay with retry/browser fallback, and zen/fullscreen modes.
- **Smart link handling** — Keeps `mobalytics.gg` and common sign-in/auth hosts inside the app; opens unrelated external links in your default browser.
- **Multilingual & RTL ready** — Follows `~/.config/omarchy/language` live with full English, Danish, and Arabic (mirrored RTL layout) catalogs.
- **Omarchy-style icon** — Flat, borderless amber diamond emblem matching Omarchy's launcher icon style.

## Requirements

On Omarchy, most dependencies are preinstalled. For a fresh Arch Linux setup:

```bash
omarchy pkg add base-devel cmake qt6-base qt6-declarative qt6-svg qt6-wayland qt6-webengine
```

*(Or with `pacman -S --needed base-devel cmake qt6-base qt6-declarative qt6-svg qt6-wayland qt6-webengine`.)*

## Install

Clone the repository, build, and install into `~/.local`:

```bash
git clone https://github.com/Viper1d/poe2-mobalytics.git
cd poe2-mobalytics
bin/build
cmake --install build --prefix ~/.local
```

Optional: refresh your icon cache so the launcher picks up the icon immediately:

```bash
gtk-update-icon-cache -f -t ~/.local/share/icons/hicolor
```

Launch **PoE 2 Mobalytics** from the app launcher (`Super + Space`), or run `poe2-mobalytics` from a terminal. You can also pass a starting URL directly:

```bash
poe2-mobalytics https://mobalytics.gg/poe-2/builds
```

## Update

```bash
cd poe2-mobalytics
git pull
bin/build
cmake --install build --prefix ~/.local
```

## Uninstall

```bash
cd poe2-mobalytics
xargs rm -f < build/install_manifest.txt
gtk-update-icon-cache -f -t ~/.local/share/icons/hicolor
```

To also remove saved cookies, cache, and bookmarks:

```bash
rm -rf ~/.local/share/poe2-mobalytics ~/.cache/poe2-mobalytics
```

## Keyboard Shortcuts

All shortcuts avoid single bare keys so typing inside website search boxes is never hijacked.

| Keys | Action |
|------|--------|
| `Ctrl+L` | Focus address bar |
| `Ctrl+R` / `F5` | Reload or stop |
| `Alt+Left` / `Alt+Right` | Back or forward |
| `Alt+Home` | Go to PoE 2 Home |
| `Ctrl+F` | Find in page |
| `Ctrl+D` | Bookmark or remove current page |
| `Ctrl+Shift+B` | Show or hide bookmarks drawer |
| `Ctrl+B` | Show or hide toolbar (hidden by default) |
| `Ctrl++` / `Ctrl+=` / `Ctrl+-` / `Ctrl+0` | Zoom in, out, or reset |
| `Ctrl+Shift+T` | Toggle system theme sync |
| `Ctrl+Shift+A` | Toggle ad blocker |
| `Ctrl+Shift+C` | Copy current URL |
| `Ctrl+Shift+O` | Open current page in default browser |
| `F11` | Toggle fullscreen |
| `F1` / `Ctrl+?` | Show or hide shortcuts overlay |
| `Escape` | Close overlay, exit find/fullscreen, or return focus to page |
| `Ctrl+Q` / `Ctrl+W` | Quit |

## Data & Configuration

| Path | Purpose |
|------|---------|
| `~/.local/share/poe2-mobalytics/state.json` | Saved bookmarks, zoom level, toolbar visibility, and theme-sync toggle (written atomically) |
| `~/.local/share/poe2-mobalytics/webengine/` | Persistent cookies, local storage, and site session |
| `~/.cache/poe2-mobalytics/webengine/` | HTTP and shader cache |

Set `POE2_NO_WEBENGINE=1` to launch only the native QML shell without initializing Chromium (useful for theme/layout testing).

## Development & Testing

```bash
# Lint QML
/usr/lib/qt6/bin/qmllint --unqualified disable src/*.qml

# Build and run the offscreen test suite
bin/test

# Inspect UI offscreen across themes and languages
POE2_NO_WEBENGINE=1 omarchy agent look app --size 1280x820 -- ./build/poe2-mobalytics
POE2_NO_WEBENGINE=1 omarchy agent look app --theme catppuccin-latte --keys "Ctrl+Shift+B Ctrl+F" -- ./build/poe2-mobalytics
POE2_NO_WEBENGINE=1 omarchy agent look app --language da --keys "F1" -- ./build/poe2-mobalytics
POE2_NO_WEBENGINE=1 omarchy agent look app --language ar --keys "Ctrl+Shift+B" -- ./build/poe2-mobalytics
```

## Notes

- **Cloudflare verification:** `mobalytics.gg` uses Cloudflare protection. If a check appears on first launch, complete it interactively in the window — the persistent profile keeps your session across restarts.
- **Browser alternative:** If you ever prefer a standard Chromium `--app=` window sharing your browser extensions and profile instead, you can use `omarchy webapp install "PoE 2 Mobalytics" https://mobalytics.gg/poe-2`.

## Changelog

### v0.1.4 — 2027-01-01
- Scoped the `Escape` shortcut so it only intercepts when a help overlay, bookmarks drawer, find bar, address bar focus, or fullscreen mode is active, letting `Escape` pass through to in-page modals on `mobalytics.gg`.
- Set `textFormat: Text.PlainText` on labels displaying external/dynamic text (load errors, bookmark titles, and bookmark URLs) to prevent unintended rich-text interpretation.

### v0.1.3 — 2027-01-01
- Updated the keyboard shortcuts overlay (`F1` / `Ctrl+?`) to include `Ctrl+=`, `Escape`, and `Ctrl+W`, with Danish and Arabic translations.
- Surfaced a user notice (`Could not save settings`) whenever persisting state fails, and re-translated active load errors live on Omarchy language switches.
- Hardened private directory setup against symlink paths, removed the unused `Qt6::DBus` CMake dependency and unused `foreground` parameter in `themeStyleScript()`, and expanded the offscreen test suite (20/20 passing on Omarchy 4.6.3-1).

### v0.1.2 — 2026-12-22
- Added a built-in network-level and cosmetic ad blocker (`Ctrl+Shift+A`, on by default), blocking major ad, header-bidding, and tracker domains before they load while keeping `mobalytics.gg`, Cloudflare checks, and sign-in hosts untouched.
- Collapsed Mobalytics' empty `ADVERTISEMENT` / `Remove all ads` fallback cards and side rails cleanly (including empty rail wrappers) and re-applied cosmetic/theme scripts across SPA route transitions.
- Added a defensive `webProfile !== null` guard on `webLoader.active` against `QQuickWebEngineView::setProfile(nullptr)`.

### v0.1.1 — 2026-12-22
- Hidden the top toolbar by default for a cleaner, frameless view (`Ctrl+B` toggles it; `Ctrl+L` reveals and focuses the address bar).
- Overlaid the 2px accent load progress bar onto the top edge of the content area so there is no gap when the toolbar is hidden.
- Updated `preview.png` and shortcut documentation to reflect the frameless default.

### v0.1.0 — 2026-12-22
- Initial release built with Qt Quick + Qt WebEngine following Omarchy app conventions.
- Synchronous C++ `QQuickWebEngineProfile` initialization (prevents Qt 6.9+ QML deprecation warnings and `WebEngineProfilePrototype` null-profile crashes).
- Live Omarchy theme, light/dark mode, Hyprland rounding, `[font] base-size`, and language sync (`en`, `da`, `ar` RTL).
- Framed address bar and find bar, atomic `QSaveFile` bookmarks drawer, zoom controls, zen/fullscreen modes, and safe scoped scrollbar/`color-scheme` CSS bridge.
- Flat borderless amber diamond `II` app icon matching Omarchy's launcher icon style.
- Automated Arch Linux CI workflow with fallback dependencies prior to `omarchy-pkgs` packaging (17/17 tests passing).

## License

[MIT](LICENSE)
