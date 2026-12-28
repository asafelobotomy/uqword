#!/bin/sh
# Two windows keep their unsaved work apart, and what a crashed second window had comes back in
# the first window's next start. Starts uQword under Xvfb, types an unsaved document in the first
# window and one in a `--new-window`, checks that each draft is in its own place and that neither
# save removed the other's, kills the second window outright (a crash), restarts the first and
# checks that it took the second one's draft in.
# Needs: xorg-server-xvfb, xdotool, imagemagick (for the pictures).
#
#   sh tests/gui/windows.sh BUILD_DIR [SHOTS_DIR]
set -eu
build=${1:?usage: windows.sh BUILD_DIR [SHOTS_DIR]}
shots=${2:-}
work=$(mktemp -d)
trap 'kill $(jobs -p) 2>/dev/null || true; rm -rf "$work"' EXIT

export HOME="$work/home" XDG_CONFIG_HOME="$work/home/.config" XDG_STATE_HOME="$work/home/.local/state"
export XDG_RUNTIME_DIR="$work/rt" XDG_CACHE_HOME="$work/home/.cache"
export DISPLAY=:96 QT_QPA_PLATFORM=xcb QT_FORCE_STDERR_LOGGING=1 QT_QUICK_BACKEND=software LC_ALL=C.UTF-8
mkdir -p "$HOME/Documents/Notes" "$XDG_RUNTIME_DIR"
chmod 700 "$XDG_RUNTIME_DIR"
state="$XDG_STATE_HOME/uqword"

shot() { [ -z "$shots" ] || { mkdir -p "$shots"; import -window root "$shots/$1.png" 2>/dev/null || true; }; }
fail() { echo "FAIL: $*"; shot failed; echo "--- uqword's output"; cat "$work/log"* 2>/dev/null; find "$state" 2>/dev/null; exit 1; }
wait_for() { # seconds, description, command...
    t=$1; what=$2; shift 2
    i=0
    until "$@" >/dev/null 2>&1; do
        i=$((i + 1)); [ $i -lt $((t * 4)) ] || fail "$what"; sleep 0.25
    done
}
# Counted afresh on every call (wait_for runs it again each time round).
at_least() { [ "$(xdotool search --onlyvisible --name "uQword" 2>/dev/null | wc -l)" -ge "$1" ]; }
has() { grep -rlq "$1" "$2" 2>/dev/null; }

Xvfb :96 -noreset -screen 0 1280x800x24 >/dev/null 2>&1 &
sleep 1

# 1. The first window, with an unsaved document.
"$build/uqword" >"$work/log1" 2>&1 &
first=$!
wait_for 15 "the first window opens" at_least 1
wait_for 5 "the socket for second launches" test -S "$XDG_RUNTIME_DIR/uqword.sock"
sleep 1
xdotool mousemove 400 300 click 1
xdotool key ctrl+n
sleep 0.5
xdotool type --delay 20 "first draft"
wait_for 8 "the first window keeps its draft" has "first draft" "$state/drafts"
echo "ok: the first window kept its unsaved document"

# 2. A second window, with one of its own. It is on top, so the click and the keys go to it.
"$build/uqword" --new-window >"$work/log2" 2>&1 &
second=$!
wait_for 15 "the second window opens" at_least 2
sleep 1
xdotool mousemove 400 300 click 1
xdotool key ctrl+n
sleep 0.5
xdotool type --delay 20 "second draft"
wait_for 8 "the second window keeps its draft in its own folder" has "second draft" "$state/windows"
sleep 3 # long enough for either window to have saved again
has "first draft" "$state/drafts" || fail "the second window's save removed the first window's draft"
has "second draft" "$state/windows" || fail "the first window's save removed the second window's draft"
has "second draft" "$state/drafts" && fail "the second window wrote into the first window's drafts"
echo "ok: two windows kept their drafts apart"

# 3. The second window crashes; the first is restarted and takes its draft in.
kill -9 $second
wait $second 2>/dev/null || true
kill $first
wait $first 2>/dev/null || true
"$build/uqword" >"$work/log3" 2>&1 &
first=$!
wait_for 15 "the first window opens again" at_least 1
wait_for 8 "the crashed window's draft is brought into the first window" has "second draft" "$state/drafts"
has "first draft" "$state/drafts" || fail "the first window's own draft was lost on restart"
[ -z "$(ls -A "$state/windows" 2>/dev/null)" ] || fail "the crashed window's folder was left behind: $(ls "$state/windows")"
kill $first

if grep -E "ReferenceError|TypeError|Unable to assign|is not a type|is not installed|Cannot read property" "$work"/log*; then
    fail "QML errors in the log"
fi
echo "ok: a crashed window's unsaved document came back in the first window"
echo "windows test passed"
