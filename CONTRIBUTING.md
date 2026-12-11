# Contributing to uQword

1. Fork the repository and create a branch from `main`.
2. Make your change and add or update tests (`tests/core`, `tests/gui`, `tests/uq`, or the Node tests beside them).
3. Run the checks (Qt 6.7+ and KSyntaxHighlighting 6):

   ```sh
   cmake -B build -G Ninja && cmake --build build && ctest --test-dir build
   node --test 'tests/**/*.test.mjs'
   qmltestrunner -import tests/uq/stub -input tests/uq
   sh tests/gui/smoke.sh build
   ```

4. Open a pull request describing what changed and why.

`AGENTS.md` lists where things live and the rules a change must keep (one undo step per edit, files under 400 lines of code).
