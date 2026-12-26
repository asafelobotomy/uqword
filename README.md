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
- **Keyboard only**: Tab writes in the text, so F6 goes to the buttons (Tab through them, Enter
  presses one) and F6 or Escape goes back.
- **Notes** (Ctrl+Shift+N): a panel listing the Markdown and text files in a notes folder
  (`~/Documents/Notes` by default), newest first, with search and a New note button.
  `[[Shopping list]]` in a note links to the note of that name: Ctrl+click it or press Alt+Return
  (a note that isn't there yet is made).
- **Spell check**: misspelt words in text, Markdown and documents get a red line (never in code).
  Right-click one or press Ctrl+. for other spellings, F7 for the next one. Uses hunspell's
  dictionary for your language.
- **Several cursors**: Alt+click, Ctrl+Alt+Down/Up, or Ctrl+Shift+D for the next place the
  selected word stands; type at all of them at once, Esc for one again.
- **Find in folder** (Ctrl+Shift+F): the lines with your words in every text file of the open
  document's folder, or of your notes; a click opens the place.
- **Formatted documents** (New document (formatted), or open an `.odt`): fonts, sizes, bold,
  italic, underline, strike-through, text colour and highlight, headings, lists, alignment and
  indents, on a page as it prints. Saved as `.odt`, so LibreOffice opens them too; export to PDF.
- **Nothing is lost**: every unsaved text, new documents and files' edits alike, is kept as you
  type, so it comes back after a crash or a logout. Auto save (when you switch away, or after a
  pause) is a setting, and so is whether uQword starts with what was open or a blank page.
- **Vim or nano keys** (Settings › Editing keys): Vim's modes, motions, operators, counts, search
  and `:w`/`:q`/`:s`; or nano's Ctrl+K/Ctrl+U cut and paste, Ctrl+O, Ctrl+X and its key bar.
- **System files**: a file you can't change opens read-only, with Edit as administrator; saving
  then asks for the password (pkexec).
- **Files as they are**: UTF-8, UTF-16 and Latin-1, LF, CRLF and CR line endings are kept as they
  were found; symlinks and permissions survive a save. Export to PDF or HTML.

![Markdown with the preview](docs/screenshots/markdown-light.png)

## Command line

```
uqword [--line N] [FILE]...     open files (a missing one is created when saved)
uqword --new-window [FILE]...   in a new window, not the open one
uqword --new-note [TITLE]       a new note in the notes folder, opened
uqword --wait FILE...           return once the files are closed (EDITOR="uqword --wait")
uqword config show [--json]     every setting with its value and default
uqword config set KEY VALUE     change one setting
uqword config reset KEY         back to the default
uqword default status [--json]  is uQword the default for text and code files?
uqword default set              make it the default for them
uqword notes [--json] [WORDS]   the notes in the notes folder, newest first
```

Settings live in `~/.config/uqword/config.json`; the open files and drafts in
`~/.local/state/uqword`. On uQ, Settings › Apps › Text editor changes them too, and the launcher
finds your notes (by title and text) and recent files, or makes a new note from what you typed.

For git and terminal programs: `git config --global core.editor "uqword --wait"`.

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

On other distributions: each release has `uqword.flatpak` (Flathub's KDE runtime). Install it with `flatpak install --user uqword.flatpak`. It follows uQ's theme when uQ is there. Saving a file as administrator needs pkexec on the host, so that one button does not work in the Flatpak. `packaging/flatpak/` holds the manifest; CI builds it and checks that it opens a window.

Or the AppImage: each release also has `uqword-x86_64.AppImage`, one file that runs on any x86_64 distribution (built on Arch with every library it needs, the C library included). Make it executable and run it. It follows uQ's theme too, but it doesn't add itself to the app menu or the file associations; an AppImage manager such as Gear Lever does that. `packaging/appimage/` holds the build; CI builds it on Arch and checks that it opens a window on Ubuntu.

## Licence

GPL-3.0-or-later.
