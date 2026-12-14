# Note++

A fast, tabbed text editor for macOS, in the spirit of the classic Windows editors: syntax
highlighting for twenty languages, powerful find and replace, line tools, themes, and a tool bar
you arrange yourself.

**[Download the latest version](https://github.com/tavellahh/note-plus-plus/releases/latest)** · [Website](https://tavellahh.github.io/note-plus-plus/) · macOS 14.4 or later, Apple silicon and Intel

```
brew install --cask tavellahh/tap/note-plus-plus
```

![Switching themes and comparing two versions of a file](docs/screenshots/demo.gif)

![Note++ with a project open](docs/screenshots/hero.png)

## Themes

Thirty themes in four groups: light, dark, retro games and retro & neon, and you can make and
share your own (see [Your own themes](#your-own-themes)). A few of them:

| | |
| --- | --- |
| ![Classic](docs/screenshots/theme-classic.png) **Classic** | ![Midnight](docs/screenshots/theme-midnight.png) **Midnight** |
| ![Outrun Neon](docs/screenshots/theme-outrun-neon.png) **Outrun Neon** | ![Final Fight](docs/screenshots/theme-final-fight.png) **Final Fight** |

<img src="docs/screenshots/theme-menu.png" alt="The theme menu" width="220" align="right">

All of them are in **Settings > Theme**:

- **Light**: Classic, Paper, Mint, High Contrast, Lavender
- **Dark**: Midnight, Charcoal, Ember, Ocean, Obsidian, Sunset
- **Retro Games**: Arcade Cabinet, Contra, Double Dragon, Final Fight, Game Boy, Mega Man,
  Metroid, Ninja Turtles, Pac-Man, Sonic, Street Fighter II, Streets of Rage, Super Mario Bros,
  Tetris
- **Retro & Neon**: Amber Terminal, Commodore 64, Matrix, Outrun Neon, Vaporwave

<sub>Game names are trademarks of their owners (among them Capcom, Nintendo, Sega, Konami,
Bandai Namco, Arc System Works, The Tetris Company and Viacom International). These are fan colour
schemes named after the games that inspired them; Note++ is not affiliated with or endorsed by
the trademark owners.</sub>

<br clear="right">

## What it does

### Find everything

Find and Replace with match case, whole word, regular expressions, wrap around and in selection,
plus Count and Mark All. A quick find bar for fast lookups, and **Find in Files** across a whole
folder, with the matches grouped by file: double click one to jump to it.

![Find in Files](docs/screenshots/find-in-files.png)

![Find and Replace](docs/screenshots/find-replace.png)

### Two files at once

Split the window side by side or one above the other and work on two documents together.

![Split view](docs/screenshots/split-view.png)

### Compare files

Compare two open documents, a document with a file on disk, with its last saved version or with
the clipboard. The two sides line up, added, removed and changed lines are coloured, and the
exact characters that changed are highlighted. Jump between differences with F7 and Shift+F7;
both sides scroll together, and the comparison updates as you edit. Whitespace, case and empty
lines can be ignored.

![Compare](docs/screenshots/compare.png)

### A tool bar that is yours

Right click the tool bar and choose **Customize Tool Bar** to pick the commands you use, put them
in your order and group them with separators.

![Customize the tool bar](docs/screenshots/customize-toolbar.png)

### And the rest

- **Tabs** that show whether a file is saved, can be reordered, close with a middle click, and
  have a menu to close others, rename, reload, move to the Trash, copy the path, show in Finder
  or open Terminal there
- **Syntax highlighting and code folding** for C, C++, C#, Java, Kotlin, JavaScript, TypeScript,
  Swift, Go, Rust, Python, HTML, XML, CSS, JSON, YAML, INI and TOML, Shell, SQL, Lua, Markdown,
  Makefiles and diffs
- **Line tools**: duplicate, join, split, move up and down, sort (plain, ignoring case or by
  length, either way), reverse, remove duplicates, remove empty lines, trim trailing space
- **Comment and uncomment** in the current language, indent, upper and lower case
- **Bookmarks**, search and bookmark, cut, copy or delete the bookmarked lines, three highlight
  colours
- **Column editing**: type text or a counting sequence of numbers on every selected line
- Line ending conversion, Base 64 and URL encoding, copy or export as **HTML and RTF**, print
- **Folder as workspace**, recent files, reopen the last closed file
- **Never loses work**: unsaved changes are kept when you quit and come back next time, and
  files changed or deleted by other programs are noticed
- The language and the line endings change with a click in the status bar
- Menus inside the window, above the tool bar, or in the macOS menu bar (Settings > Preferences)
- macOS style alerts with buttons named after what they do

![Alert](docs/screenshots/alert.png)

## Installing

With [Homebrew](https://brew.sh): `brew install --cask tavellahh/tap/note-plus-plus`, then step 3.

Or by hand:

1. Download `Note++-<version>-macOS-universal.zip` from the
   [latest release](https://github.com/tavellahh/note-plus-plus/releases/latest) and unzip it.
2. Drag **Note++** into your **Applications** folder.
3. The app is not notarized by Apple, so the first time macOS will refuse to open it. Open
   **System Settings > Privacy & Security**, scroll down and click **Open Anyway** next to the
   message about Note++. You only need to do this once.

   Or, in Terminal: `xattr -dr com.apple.quarantine /Applications/Note++.app`

## Your own themes

Every theme is a small JSON file. The easiest way to make one: choose the closest theme,
**Settings > Theme > Export Current Theme...**, change the colours, then
**Settings > Theme > Import Theme...**. The format and the list of colours are in
[themes/README.md](themes/README.md).

To share a theme with everyone, open a pull request that adds your file to the
[themes](themes) folder: it will ship with the next version.

## Shortcuts that differ from Windows editors

| Command | Shortcut |
| --- | --- |
| Replace | Command+Option+F |
| Find in Files | Command+Shift+F |
| Find Next / Previous | Command+G / Command+Shift+G (F3 / Shift+F3 also work) |
| Go to Line | Command+L |
| Select Next Instance | Command+D |
| Duplicate Line | Command+Shift+D |
| Toggle Comment | Command+/ |
| Fold / Unfold level N | Command+Option+N / Command+Option+Control+N |
| Next / Previous Tab | Control+Tab / Control+Shift+Tab |
| Full Screen | Command+Control+F |
| Compare / Clear Compare | Command+Option+C / Command+Option+X |
| Compare to Saved Version | Command+Option+D |
| Next / Previous Difference | F7 / Shift+F7 |

## Building from source

```
brew install qt cmake ninja
./install-macos.sh
```

That builds the application, bundles Qt inside it, signs it and installs it as
`/Applications/Note++.app`. Use `./install-macos.sh --no-run` to skip launching it.
`./package-release.sh` makes the zip that goes into a release: one application for Apple silicon
and Intel, built with the universal Qt from qt.io (the script explains how to get it, Homebrew's
Qt is Apple silicon only).

### Tests and screenshots

```
cmake -S . -B build -DNOTE_TESTS=ON && cmake --build build
QT_QPA_PLATFORM=offscreen ./build/tests/note_tests
./build/tests/note_screenshots docs/screenshots
./make-demo-gif.sh   # docs/screenshots/demo.gif, needs ffmpeg
```

`note_screenshots` opens the sample project in `tests/demo` and takes every picture on this page
again, so they can be refreshed after a change. A window appears on screen while it runs. Only a
few themes are pictured; add `--all-themes` to render every theme when checking a new one.

## Layout

| Path | What is there |
| --- | --- |
| `src/` | The application |
| `src/Languages.cpp` | Every language: extensions, keywords and colours. Adding one starts here. |
| `src/Themes.cpp` | The built-in themes |
| `themes/` | Themes as files, shipped with the app. Contributions go here. |
| `thirdparty/` | The text editing engine, Scintilla and Lexilla, unmodified from scintilla.org |
| `resources/` | Application icon, tool bar icons and the bundle's Info.plist |
| `tests/` | Automated tests, the screenshot generator and its sample project |
| `docs/screenshots/` | The pictures on this page |

## Contributing

Note++ is free and open to everyone. Issues, ideas, themes and pull requests are welcome: see
[CONTRIBUTING.md](CONTRIBUTING.md).

## License

Note++ is copyright 2026 Hernan Tavella and the Note++ contributors, and is free software under the
GNU General Public License, version 3 ([LICENSE](LICENSE)). You can use, change and share it; if you
distribute Note++ or a work based on it, keep the attribution described in [NOTICE](NOTICE):
"Based on Note++ by Hernan Tavella and the Note++ contributors".

Text editing is done by [Scintilla and Lexilla](https://www.scintilla.org), copyright Neil Hodgson,
used under their own license, included in `thirdparty/`. Tool bar icons are from
[Lucide](https://lucide.dev), ISC license, included in `resources/icons/LICENSE.txt`.
