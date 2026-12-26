# Agent notes for uQword

| Path | What |
|---|---|
| `src/config, fileio, textops, notes, session, mimetypes, defaultapp, syntaxtheme, cli` | `uqword_core`: no window. The CLI and `tests/core` use only this |
| `src/app` | the `App` QML singleton: settings, files in and out, languages, notes, session, export |
| `src/editorhelper` | per-editor C++ help: the highlighter, find/replace, one-step edits (`replaceRange`) |
| `src/linenumbers` | the line-number gutter (QQuickPaintedItem over the text layout) |
| `src/portalprint, printjob` | Print: the portal's PreparePrint and Print calls (no printer code; the same `portalprint` is in uQview) and the pages as a PDF for the paper chosen. QML: `PrintJob` |
| `src/instance` | one window per session: a local socket hands files to the running window |
| `qml/` | the window; pure helpers in `qml/logic.js` and `qml/markdown.js` (Node-tested) |
| `uq/pages/uqword` | the uQ Settings page (uq_api 2); every command is a `uqword` subcommand |

Rules: an edit from QML goes through `EditorHelper.replaceRange` so it is one undo step. Never
give the TextArea a large `bottomPadding`: QQuickTextEdit stops drawing lines past
height − padding. The `App` singleton has no default constructor (QML would make a second one).
Every text the uQ page shows goes through `UqLabel`. Keep files under 400 lines of code.

Verify: `cmake --build build && ctest --test-dir build && node --test 'tests/**/*.test.mjs' &&
qmltestrunner -import tests/uq/stub -input tests/uq && sh tests/gui/smoke.sh build && sh tests/gui/windows.sh build && sh tests/gui/odt.sh build && sh tests/gui/print.sh build`.
A new window key goes in `qml/KeysHelp.qml` too (`tests/gui/keys.test.mjs` checks).

Release: bump `VERSION` (and the metainfo release) in a PR; merging it tags vX.Y.Z and runs
release.yml, whose `aur` artifact holds the AUR files. The AUR push is manual.
