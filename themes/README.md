# Themes

Every `.json` file in this folder is bundled with Note++ and shows up under **Settings > Theme**.

## Making a theme

The quickest way: pick the theme closest to what you want, choose **Settings > Theme > Export
Current Theme...**, edit the colours in the file, then **Settings > Theme > Import Theme...**.
Imported themes are copied to `~/Library/Application Support/Tavella/Note++/themes`
(**Open Themes Folder** takes you there). After editing a file in that folder, use
**Reload Themes**.

## Format

```json
{
    "name": "My Theme",
    "category": "Retro Games",
    "dark": true,
    "colors": {
        "background": "#1e1e1e",
        "foreground": "#d4d4d4"
    }
}
```

`name` is required. `category` is optional and picks the group in the theme menu (Light, Dark,
Retro Games, Retro & Neon or a new one); without it the theme goes under Light or Dark.
`dark` says whether it is a dark theme. Any colour left out is taken from
Classic for a light theme and from Charcoal for a dark one, so a theme can be as short as a few
lines.

| Key | Where it shows |
| --- | --- |
| `background`, `foreground` | Text area and plain text |
| `caret`, `caretLine` | The cursor and the band on its line |
| `selection` | Selected text |
| `lineNumbers`, `margin`, `foldMargin` | Line numbers, the margins and the folding column |
| `indentGuide`, `braceMatch`, `whitespace` | Indentation guides, matching brackets, visible spaces |
| `comment`, `keyword`, `type`, `string`, `number`, `operator`, `preprocessor`, `attribute`, `removed` | Syntax highlighting |
| `chrome`, `chromeText`, `border` | Menu bar, tool bar, status bar and their lines |
| `tab`, `tabText`, `accent` | Inactive tabs and the edge of the active one |

Colours are written as `#rrggbb`.

## Sharing a theme

Open a pull request that adds your `.json` file to this folder. Please check that the text is
easy to read on the background, and include a screenshot in the pull request.
