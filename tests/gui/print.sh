#!/bin/sh
# Print (Ctrl+P): the desktop's print window is asked, and what it gets to print is the document
# as pages for the paper and the pages chosen there. The print window here is a stand-in
# (fake-print-portal.py) that answers at once and keeps the document it is given.
# Needs: xorg-server-xvfb, xdotool, imagemagick, dbus, python-gobject, poppler (pdfinfo, pdftotext).
#
#   sh tests/gui/print.sh BUILD_DIR [SHOTS_DIR]
set -eu
build=${1:?usage: print.sh BUILD_DIR [SHOTS_DIR]}
shots=${2:-}
here=$(cd "$(dirname "$0")" && pwd)
if [ -z "${PRINT_TEST_BUS:-}" ]; then
    PRINT_TEST_BUS=1 exec dbus-run-session -- sh "$0" "$@"
fi
work=$(mktemp -d)
trap 'kill $(jobs -p) 2>/dev/null || true; rm -rf "$work"' EXIT

export HOME="$work/home" XDG_CONFIG_HOME="$work/home/.config" XDG_STATE_HOME="$work/home/.local/state"
export XDG_RUNTIME_DIR="$work/rt" XDG_CACHE_HOME="$work/home/.cache"
export DISPLAY=:96 QT_QPA_PLATFORM=xcb QT_FORCE_STDERR_LOGGING=1 QT_QUICK_BACKEND=software LC_ALL=C.UTF-8
mkdir -p "$HOME" "$XDG_RUNTIME_DIR" "$work/out"
chmod 700 "$XDG_RUNTIME_DIR"
# 300 numbered lines: several pages on any paper.
i=1; while [ $i -le 300 ]; do echo "line $i of the long list"; i=$((i + 1)); done > "$work/list.txt"
printf '# Minutes\n\nThe **budget** was agreed.\n' > "$work/minutes.md"

shot() { [ -z "$shots" ] || { mkdir -p "$shots"; import -window root "$shots/$1.png" 2>/dev/null || true; }; }
fail() { echo "FAIL: $*"; shot failed; echo "--- uqword's output"; cat "$work/log"* 2>/dev/null; exit 1; }
wait_for() { # seconds, description, command...
    t=$1; what=$2; shift 2
    i=0
    until "$@" >/dev/null 2>&1; do
        i=$((i + 1)); [ $i -lt $((t * 4)) ] || fail "$what"; sleep 0.25
    done
}
window() { xdotool search --name "$1"; }
pages() { pdfinfo "$1" | awk '/^Pages:/ {print $2}'; }
paper() { pdfinfo "$1" | awk '/^Page size:/ {printf "%.0fx%.0f", $3, $5}'; }

Xvfb :96 -noreset -screen 0 1280x800x24 >/dev/null 2>&1 &
sleep 1
echo '{}' > "$work/answer.json"
python3 "$here/fake-print-portal.py" "$work/out" "$work/answer.json" &
sleep 1

# 1. A text file on A4: every line is there, over several pages, each with its number.
"$build/uqword" "$work/list.txt" >"$work/log1" 2>&1 &
pid=$!
wait_for 15 "the window opens" window "list.txt"
sleep 1
xdotool mousemove 400 400 click 1
xdotool key ctrl+p
wait_for 15 "the text reaches the printer" test -s "$work/out/list.txt.pdf"
sleep 0.5
all=$(pages "$work/out/list.txt.pdf")
[ "$all" -ge 3 ] || fail "300 lines printed as $all pages"
[ "$(paper "$work/out/list.txt.pdf")" = 595x842 ] || fail "A4 came out as $(paper "$work/out/list.txt.pdf")"
pdftotext -layout "$work/out/list.txt.pdf" "$work/out/all.txt"
grep -q "line 1 of the long list" "$work/out/all.txt" && grep -q "line 300 of the long list" "$work/out/all.txt" \
    || fail "the printed pages don't hold the first and the last line"
grep -Eq "list.txt +· +1 / $all" "$work/out/all.txt" || fail "no page number at the foot: $(tail -n 3 "$work/out/all.txt")"
shot print-text
rm "$work/out/list.txt.pdf"

# 2. Page 2 only, on Letter turned sideways: one page, and it is the second.
echo '{"width": 215.9, "height": 279.4, "orientation": "landscape", "pages": "1"}' > "$work/answer.json"
xdotool key ctrl+p
wait_for 15 "one page reaches the printer" test -s "$work/out/list.txt.pdf"
sleep 0.5
[ "$(pages "$work/out/list.txt.pdf")" = 1 ] || fail "page 2 printed as $(pages "$work/out/list.txt.pdf") pages"
[ "$(paper "$work/out/list.txt.pdf")" = 792x612 ] || fail "Letter sideways came out as $(paper "$work/out/list.txt.pdf")"
pdftotext -layout "$work/out/list.txt.pdf" "$work/out/one.txt"
grep -Eq "· +2 / " "$work/out/one.txt" || fail "the one page isn't page 2: $(tail -n 2 "$work/out/one.txt")"
! grep -q "line 1 of the long list" "$work/out/one.txt" || fail "page 2 holds the first line"
kill $pid; wait $pid 2>/dev/null || true
echo "ok: a text file prints on the paper chosen, all of it or the pages asked for, with page numbers"

# 3. A Markdown note prints formatted, as Export as PDF writes it: no marks in the text.
echo '{}' > "$work/answer.json"
"$build/uqword" "$work/minutes.md" >"$work/log2" 2>&1 &
pid=$!
wait_for 15 "the window opens on the note" window "minutes.md"
sleep 1
xdotool mousemove 400 400 click 1
xdotool key ctrl+p
wait_for 15 "the note reaches the printer" test -s "$work/out/minutes.md.pdf"
sleep 0.5
pdftotext -layout "$work/out/minutes.md.pdf" "$work/out/md.txt"
grep -q "The budget was agreed." "$work/out/md.txt" || fail "the note printed as: $(cat "$work/out/md.txt")"
rm "$work/out/minutes.md.pdf"

# 4. Cancel in the print window prints nothing.
echo '{"cancel": true}' > "$work/answer.json"
xdotool key ctrl+p
sleep 2
[ ! -e "$work/out/minutes.md.pdf" ] || fail "a cancelled print was printed"
kill $pid; wait $pid 2>/dev/null || true
if grep -E "ReferenceError|TypeError|Unable to assign|is not a type|is not installed|Cannot assign" "$work"/log*; then
    fail "QML errors in the log"
fi
echo "ok: a Markdown note prints formatted, and Cancel prints nothing"
echo "print test passed"
