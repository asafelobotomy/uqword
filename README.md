# uQword

uQ's text editor: notes, plain text and code in one quick window that follows the uQ theme. It
takes the place of KWrite and Marknote on uQ.

![Code in uQword](docs/screenshots/code.png)

## What it does

- **Tabs** for every open file, with line numbers, the current line shaded and matching brackets
  marked. Opening a file while uQword is open adds a tab to that window.
- **Code colours** for hundreds of languages (KDE's KSyntaxHighlighting), drawn in the uQ theme's
  colours and redrawn when the theme changes.
- **Find and replace** (Ctrl+F, Ctrl+H) with case, whole-word and regular-expression toggles,
  `\1` and `$1` in replacements, and a count of matches. Go to line (Ctrl+G).
- **Editing helpers**: Tab and Shift+Tab indent lines, Enter keeps the indent, brackets and quotes
  close themselves, Ctrl+/ comments lines in the file's language, Ctrl+D duplicates and
  Alt+Up/Down moves lines.
- **Lines menu**: sort A to Z or Z to A (2 before 10), remove duplicate or blank lines, remove
  spaces at line ends, and UPPER, lower or Title case, on the selected lines or the whole file.
  Show spaces, tabs and line ends from the menu.
- **Files changed elsewhere**: a file another program changes reloads by itself. If you have
  edits, a bar asks whether to reload or keep yours, and nothing is saved over the newer file
  until you choose. Ctrl+Shift+T reopens a closed tab where you were.
- **Markdown**: a formatting bar (headings, bold, italic, lists, check boxes, links, tables) and a
  live preview beside the text. Ctrl+Return ticks a check box.
- **Notes** (Ctrl+Shift+N): a panel listing the Markdown and text files in a notes folder
  (`~/Documents/Notes` by default), newest first, with search and a New note button.
- **Nothing is lost**: unsaved new documents are kept as drafts and come back with the open files
  the next time uQword starts.
- **Files as they are**: UTF-8, UTF-16 and Latin-1, LF, CRLF and CR line endings are kept as they
  were found; symlinks and permissions survive a save. Export to PDF or HTML.

![Markdown with the preview](docs/screenshots/markdown-light.png)

## Command line

```
uqword [--line N] [FILE]...     open files (a missing one is created when saved)
uqword --new-window [FILE]...   in a new window, not the open one
uqword config show [--json]     every setting with its value and default
uqword config set KEY VALUE     change one setting
uqword config reset KEY         back to the default
uqword default status [--json]  is uQword the default for text and code files?
uqword default set              make it the default for them
uqword notes [--json] [WORDS]   the notes in the notes folder, newest first
```

Settings live in `~/.config/uqword/config.json`; the open files and drafts in
`~/.local/state/uqword`. On uQ, Settings › Apps › Text editor changes them too.

## Build

Needs Qt 6.7+ (base, declarative, svg) and KSyntaxHighlighting 6 (Arch: `syntax-highlighting`).

```
cmake -B build -G Ninja
cmake --build build
ctest --test-dir build
node --test 'tests/**/*.test.mjs'
```

## Install

From the AUR: `uqword`. Bindle installs it as part of uQ's apps.

## Licence

GPL-3.0-or-later.
