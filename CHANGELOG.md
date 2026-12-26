# Changelog

## 0.7.0 — 2026-12-26

### Added

- **Spell check.** Misspelt words in text, Markdown and documents get a red line (code is left
  alone, and so are `code` and [[links]] in Markdown). Right-click one, or press Ctrl+. with the
  cursor in it, for other spellings and "Add to the dictionary"; F7 goes to the next one. It uses
  the hunspell dictionary of your system's language (`spell_language` picks another) and can be
  turned off in Settings.
- **Several cursors.** Alt+click puts one more cursor where you click, Ctrl+Alt+Down and
  Ctrl+Alt+Up one on the next line, Ctrl+Shift+D selects the word and then the next place it
  stands. Typing, Backspace, Delete, paste and the arrow keys act at all of them and undo
  together; Esc goes back to one.
- **Find in folder** (Ctrl+Shift+F, also in the menu): every line with the words in the files of
  the open document's folder and the folders inside it, or in your notes. A click opens the file
  at the place. Hidden files, files that aren't text and very big ones are passed over.
- **Links between notes.** `[[Shopping list]]` in a Markdown note leads to the note of that name
  beside it or in the notes folder: Ctrl+click it, press Alt+Return in it, or click it in the
  preview. A note that doesn't exist yet is made.

### Changed

- New dependency: `hunspell` (dictionaries such as `hunspell-en_us` are optional).

## 0.6.0 — 2026-12-26

- **Print.** Ctrl+P, or Print… in the menu, opens the desktop's print window (on uQ, uQportal's): choose the printer, the paper, which way up and which pages. The pages are laid out as Export as PDF lays them out: a Markdown note and a rich text document print formatted, plain text and code in a fixed-width font. Each page has the document's name and "page / pages" at its foot. With no printer set up, the print window prints to a PDF file. With nano keys, where Ctrl+P moves up a line, Print is in the menu.
- CI: `tests/gui/print.sh` prints a long text file and a Markdown note with a stand-in print window and checks the pages, the paper, the page numbers and that Cancel prints nothing.

## 0.5.0 — 2026-12-26

- **Two windows no longer lose each other's unsaved documents.** A second window (`uqword --new-window`) now keeps its unsaved work in a place of its own. Before, both windows wrote the same list, and each save deleted what the other had kept. If a second window stops without warning, its unsaved documents open in the first window the next time uQword starts.
- **Opening a file while uQword is busy no longer starts a second window.** A launch now waits up to 30 seconds for the running window to take the file. Before, it gave up after 3.
- **An .odt from another program is not quietly reduced.** uQword can't keep pictures, drawings, footnotes, comments, tracked changes or page headers. When a file has any of them, a bar says which, and Save does nothing until you choose **Save a copy…** or **Save here anyway**. Auto save leaves such a file alone as well.
- **Files in a folder you can't add files to can be saved.** A file you may change, in a folder you may not, used to fail with "Couldn't save".
- **A list of keyboard shortcuts.** F1, or Keyboard shortcuts in the menu, shows every key.
- A new document made from the welcome page takes the cursor, so you can type at once.

## 0.4.0 — 2026-12-23

- **The buttons can be reached with the keyboard.** Tab writes in the text, so **F6** goes to the top bar; from there Tab goes through every button, the formatting bar and the status bar, and a ring shows where you are. Enter or Space presses one. F6 or Escape goes back to the text, and so does a button that is done, such as Save.

## 0.3.6 — 2026-12-22

- **Text from outside, such as a file name, is shown as plain text.** Before, text written like a web page could make the app load a picture from the internet.

## 0.3.5 — 2026-12-22

- Screen readers say what each tab and every search and settings field is. A tab with changes says that it isn't saved.

## 0.3.4 — 2026-12-22

- **Scroll bars are thin and stay where you can see them.** Every list shows a thin scroll bar while there is more than fits, in uQ's colours and with room of its own, so it never covers a row. Settings › Look and layouts › Windows in uQ sets how wide it is and whether it hides until you scroll (uQ 0.3.112 or newer).

## 0.3.3 — 2026-12-22

- Every problem this app can report has a way out in uQ's Settings › Problems: a button that fixes it, a page to open or a command to copy. A crash record can be read only by you.
- When look=see>do_ can't list your recent documents, uQ says so and what to do.

## 0.3.2 — 2026-12-22

- **Changed settings stand out.** In the app's settings and on its page in uQ Settings, a setting that isn't at its default is tinted, and a button beside it says what the default is and puts it back. The highlighter button in uQ Settings turns the marks off everywhere.

## 0.3.1 — 2026-12-21

- **Opens about a third faster.** Settings, the menu, the file dialogs and the other dialogs are built the first time you open them, not before the window shows.

## 0.3.0 — 2026-12-14

- **Every click has a keyboard path**, so a mouse alone, a keyboard alone and a controller alone (which uQ turns into arrows, Return, Escape and Tab) do the same things:
  - The text and highlight colour pickers take the keyboard: Tab goes through the colours, Return or Space picks one, with uQ's focus ring.
  - With nano keys, Alt+G (nano's M-G) goes to a line, as Ctrl+G does with the standard keys.
- CI: uQ's uq-nav kit (`scripts/check-uq-nav.sh`) fails the build on a click target the keyboard can't reach.

## 0.2.4 — 2026-12-11

- **Settings page looks like uQ's own.** An icon on every setting row in its uQ Settings page, as uQ's own rows have.

## 0.2.3 — 2026-12-11

- Menus, drop-downs and messages come from uQ's shared controls (uq-qml 1.0.0), so they look and behave as in the other uQ apps.
- Settings and Make default use uQ's shared code (uq-qtapp 1.0.0) to read and write the settings file and `mimeapps.list`; the keys and file types are unchanged.

## 0.2.2 — 2026-12-09

- **The Markdown preview reaches nothing by being read.** A picture that would be fetched from the network (`![x](https://…)`, an `<img>` tag, a reference-style picture) is shown as a plain link, so opening a note from elsewhere never contacts a server. Pictures on this computer are shown as before.
- **Links in the preview open only web pages and mail.** A link to a local file or to another program's address does nothing when clicked. (Security audit 2026-12-09.)

## 0.2.1 — 2026-12-07

- uQ's shared kits at 1.2.0. uq-consts 1.2.0 teaches its path helpers about Flatpak; uQword only carries its QML files (`UqThemeBase.qml`, `UqPick.qml`), where just the version line changes, so nothing looks or works differently. CI's shared uQ workflows are pinned at uQ 0.3.85.

## 0.2.0 — 2026-12-05

- **An AppImage for any distribution.** Each release also gets `uqword-x86_64.AppImage`: built on Arch with every library it loads (Qt, the C library and loader included), so the one file runs on old and new distributions alike. CI builds it on every pull request, then launches it on Ubuntu and checks that it opens a window and follows a uQ theme change.
- **A Flatpak for other distributions.** Each release gets `uqword.flatpak`, built on Flathub's KDE runtime (6.11). Saving as administrator needs pkexec on the host, so it is the one thing the Flatpak cannot do. CI builds it on every pull request, installs it and checks that it opens a window and follows a uQ theme change. The AUR package stays the way to install on Arch.
- **Make default works from a Flatpak.** Inside a Flatpak the app writes the host's `~/.config/mimeapps.list`, not its own sandbox copy.
- **uq-theme 1.2.0.** Inside a Flatpak the app reads uQ's theme from the host's `~/.local/state/uq`, not its own sandbox folder.

## 0.1.4 — 2026-12-05

- Errors, codes and ids have a Copy to clipboard icon beside them that copies exactly what they say (uQ's uq-copy kit).

## 0.1.3 — 2026-12-04

- **A choice looks the same as everywhere in uQ.** In every menu and drop-down list, the entry in effect (a ticked entry, the current style, font or size) is a solid fill in the accent colour with a frame, and the entry under the pointer or the keyboard is the same fill and frame seen through. The language picker, the notes list and the recent files on the start page follow it (uQ's `UqPick`, from `uq-consts` 1.1.0).

## 0.1.2 — 2026-12-04

- **The mouse wheel only scrolls.** Turning the wheel with the pointer over the style, font or size box in the format bar, or a box in Settings, changed it. The wheel now scrolls the view and never changes a control (uQ's `uq-wheel` kit, pinned in `uq/native.toml`). An open drop-down list still scrolls. The page in uQ Settings gets the same fix with uQ 0.3.65.

## 0.1.1 — 2026-12-03

- **uQword shows under one heading in app menus.** Its launcher entry named two main categories (Utility and Development), so menus that group by category listed it twice; it is now `Utility;TextEditor;` (found in the 2026-12-03 audit).

## 0.1.0 — 2026-12-01

First release: uQ's text editor, replacing KWrite and Marknote.

- Tabs, line numbers, the current line and matching brackets marked, code colours in the uQ
  theme (KSyntaxHighlighting), find and replace with regular expressions, go to line.
- Markdown formatting bar and live preview; a Notes panel over `~/Documents/Notes`.
- Unsaved new documents kept as drafts between runs; open files restored.
- Keeps each file's encoding and line endings; export to PDF or HTML.
- A file changed by another program reloads by itself; with edits here, a bar asks whether to
  reload or keep yours, and saving waits for that choice. A deleted file keeps its text.
- Lines menu: sort (numbers in number order), remove duplicates, remove spaces at line ends,
  remove blank lines, upper, lower and title case (Ctrl+U, Ctrl+Shift+U, F9).
- Show spaces, tabs and line ends; reopen a closed tab (Ctrl+Shift+T); S and D keys in the
  save-changes dialog.
- Formatted documents saved as .odt: fonts, sizes, bold/italic/underline/strike, colours,
  headings, lists, alignment and indents.
- Unsaved edits are kept as you type and come back after a crash; auto save setting; start with
  what was open or a blank page.
- Vim and nano keys; `--wait` for git and terminals; `--new-note`.
- Notes and recent files in uQ's launcher, and a New note action on uQword's row.
- Edit system files as administrator (pkexec); drop files on the window to open them.
- `uqword config`, `default` and `notes` commands, and a Text editor page in uQ Settings.
- Problem codes UQWORD-001 to 003 for uQ's Problems page.
