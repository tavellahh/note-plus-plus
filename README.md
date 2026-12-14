# Note++

A text editor for macOS, fast and plain, with tabs and syntax highlighting.

![Note++ with the Classic theme](docs/screenshots/classic.png)

| Midnight | Paper | Charcoal |
| --- | --- | --- |
| ![Midnight theme](docs/screenshots/midnight.png) | ![Paper theme](docs/screenshots/paper.png) | ![Charcoal theme](docs/screenshots/charcoal.png) |

## Features

- Tabs with a saved or unsaved icon, reordering, middle click to close, double click to open a new
  one, and a context menu (close others, close left or right, rename, reload, move to Trash, copy
  path, show in Finder, open Terminal there)
- A second view, side by side or one above the other
- Syntax highlighting and code folding for C, C++, C#, Java, Kotlin, JavaScript, TypeScript, Swift,
  Go, Rust, Python, HTML, XML, CSS, JSON, YAML, INI and TOML, Shell, SQL, Lua, Markdown, Makefiles
  and diffs
- Find and Replace with match case, whole word, regular expressions, wrap around, in selection,
  count and mark all; a quick find bar; Find in Files with results by file
- Line operations: duplicate, join, split, move up or down, sort (plain, ignoring case, by length,
  either direction), reverse, remove duplicates, remove empty lines, trim trailing space
- Comment and uncomment for the current language, indent, upper and lower case
- Bookmarks, search and bookmark, cut, copy or delete bookmarked lines, three highlight styles
- Column editing: insert text or a counting sequence of numbers on every selected line
- Line ending conversion, Base 64 and URL encoding, copy or export as HTML and RTF, print
- Folder as workspace, recent files, restore the last closed file
- Keeps unsaved work between runs, notices files changed or deleted by other programs
- Eight themes under Settings > Theme: Classic, Paper, Mint and High Contrast (light), Midnight,
  Charcoal, Ember and Ocean (dark). They colour the text, the syntax highlighting, the tabs, the
  tool bar, the menu bar and the status bar
- A tool bar you can change: right click it, or View > Panels > Customize Tool Bar, to pick the
  commands, their order and the separators
- Menus inside the window, above the tool bar, or in the macOS menu bar (Settings > Preferences)
- The language and the line endings can be changed by clicking them in the status bar
- Messages in the macOS alert style, with buttons named after what they do

  ![Alert](docs/screenshots/alert.png)
- macOS shortcuts throughout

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

## Building

```
brew install qt cmake ninja
./install-macos.sh
```

That builds the application, bundles Qt inside it, signs it and installs it as
`/Applications/Note++.app`. Use `./install-macos.sh --no-run` to skip launching it.

Requires macOS 15 or later, which is what the Homebrew build of Qt targets.

## Layout

| Path | What is there |
| --- | --- |
| `src/` | The application |
| `src/Languages.cpp` | Every language: extensions, keywords and colours. Adding one starts here. |
| `src/Themes.cpp` | The colour themes. Adding one is a block of colours in this file. |
| `docs/screenshots/` | The pictures in this page |
| `thirdparty/` | The text editing engine, Scintilla and Lexilla, unmodified from scintilla.org |
| `resources/` | Application icon, tool bar icons and the bundle's Info.plist |
| `tests/` | Automated tests: `cmake -B build -DNOTE_TESTS=ON`, build, then run `build/tests/note_tests` |

## Contributing

Issues and pull requests are welcome. Fork the repository, work on a branch and open a pull request
against `main`.

## License

Note++ is copyright 2026 Hernan Tavella and released under the GNU General Public License,
version 3. See [LICENSE](LICENSE).

Text editing is done by [Scintilla and Lexilla](https://www.scintilla.org), copyright Neil Hodgson,
used under their own license, included in `thirdparty/`. Tool bar icons are from
[Lucide](https://lucide.dev), ISC license, included in `resources/icons/LICENSE.txt`.
