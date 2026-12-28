#!/bin/sh
# Starts uQword under Xvfb, types into a new file and saves it, then checks the file on disk,
# that a second `uqword FILE` opens in the running window, and that unsaved text comes back as a
# draft after a restart. Exits non-zero on any QML error or failed check.
# Needs: xorg-server-xvfb, xdotool, imagemagick.
#
#   sh tests/gui/smoke.sh BUILD_DIR [SHOTS_DIR]
set -eu
build=${1:?usage: smoke.sh BUILD_DIR [SHOTS_DIR]}
shots=${2:-}
work=$(mktemp -d)
trap 'kill $(jobs -p) 2>/dev/null || true; rm -rf "$work"' EXIT

export HOME="$work/home" XDG_CONFIG_HOME="$work/home/.config" XDG_STATE_HOME="$work/home/.local/state"
export XDG_RUNTIME_DIR="$work/rt" XDG_CACHE_HOME="$work/home/.cache"
export DISPLAY=:97 QT_QPA_PLATFORM=xcb QT_FORCE_STDERR_LOGGING=1 QT_QUICK_BACKEND=software LC_ALL=C.UTF-8
mkdir -p "$HOME/Documents/Notes" "$XDG_RUNTIME_DIR"
chmod 700 "$XDG_RUNTIME_DIR"
printf '# Groceries\nMilk\n' > "$HOME/Documents/Notes/Groceries.md"
printf 'int main()\n{\n    return 0;\n}\n' > "$work/main.cpp"

fail() { echo "FAIL: $*"; echo "--- uqword's output"; cat "$work/log"* 2>/dev/null; exit 1; }
wait_for() { # seconds, description, command...
    t=$1; what=$2; shift 2
    i=0
    until "$@" >/dev/null 2>&1; do
        i=$((i + 1)); [ $i -lt $((t * 4)) ] || fail "$what"; sleep 0.25
    done
}
window() { xdotool search --name "$1"; }
shot() { [ -z "$shots" ] || { mkdir -p "$shots"; import -window root "$shots/$1.png"; }; }

Xvfb :97 -noreset -screen 0 1280x800x24 >/dev/null 2>&1 &
sleep 1

# 1. Type into a file that doesn't exist yet and save it with Ctrl+S.
"$build/uqword" "$work/new.txt" >"$work/log1" 2>&1 &
pid=$!
wait_for 15 "the window opens" window "new.txt"
wait_for 5 "the socket for second launches" test -S "$XDG_RUNTIME_DIR/uqword.sock"
sleep 1
xdotool mousemove 400 300 click 1
sleep 0.3
xdotool type --delay 20 "hello from uQword"
xdotool key Return
xdotool type --delay 20 "second line"
sleep 0.3
xdotool key ctrl+s
wait_for 5 "the file is saved" test -s "$work/new.txt"
[ "$(cat "$work/new.txt")" = "$(printf 'hello from uQword\nsecond line')" ] || fail "saved text: $(cat "$work/new.txt")"
[ "$(tail -c1 "$work/new.txt" | od -An -c | tr -d ' ')" = '\n' ] || fail "final line break"

# 2. A second launch hands the file to the running window and exits.
"$build/uqword" "$work/main.cpp" >"$work/log2" 2>&1 || fail "second launch failed"
wait_for 5 "main.cpp opens in the running window" window "main.cpp"
kill -0 $pid || fail "the first window went away"
sleep 1
shot code

# 3. Unsaved text in a new document is kept as a draft and comes back after a restart.
xdotool key ctrl+n
sleep 0.5
xdotool type --delay 20 "draft kept"
sleep 3 # drafts are written a moment after typing stops
kill $pid
wait $pid 2>/dev/null || true
"$build/uqword" >"$work/log3" 2>&1 &
pid=$!
wait_for 15 "the window opens again" window "uQword"
wait_for 5 "the draft is back" sh -c "grep -rl 'draft kept' '$XDG_STATE_HOME/uqword/drafts'"
sleep 1
shot restored
kill $pid

if grep -E "ReferenceError|TypeError|Unable to assign|is not a type|is not installed|Cannot read property" "$work"/log*; then
    fail "QML errors in the log"
fi
echo "smoke test passed"
