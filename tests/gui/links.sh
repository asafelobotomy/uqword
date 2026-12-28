#!/bin/sh
# Links between notes and Find in folder: Alt+Return on a [[link]] opens the note of that name
# beside the open one, a link to a note that doesn't exist makes it, and Ctrl+Shift+F finds
# words in the files of the open document's folder and opens the place.
# Needs: xorg-server-xvfb, xdotool, imagemagick.
#
#   sh tests/gui/links.sh BUILD_DIR [SHOTS_DIR]
set -eu
build=${1:?usage: links.sh BUILD_DIR [SHOTS_DIR]}
shots=${2:-}
work=$(mktemp -d)
trap 'kill $(jobs -p) 2>/dev/null || true; rm -rf "$work"' EXIT

export HOME="$work/home" XDG_CONFIG_HOME="$work/home/.config" XDG_STATE_HOME="$work/home/.local/state"
export XDG_RUNTIME_DIR="$work/rt" XDG_CACHE_HOME="$work/home/.cache"
export DISPLAY=:93 QT_QPA_PLATFORM=xcb QT_FORCE_STDERR_LOGGING=1 QT_QUICK_BACKEND=software LC_ALL=C.UTF-8
notes="$work/trip"
mkdir -p "$HOME" "$XDG_RUNTIME_DIR" "$notes/plans/old"
chmod 700 "$XDG_RUNTIME_DIR"
printf 'See [[Packing list]] and [[Places to eat]].\n' > "$notes/Index.md"
printf '# Packing list\n\n- passport\n- umbrella\n' > "$notes/Packing list.md"
printf 'Day 1: the museum\nDay 2: bring the umbrella to the harbour\n' > "$notes/plans/old/days.txt"

shot() { [ -z "$shots" ] || { mkdir -p "$shots"; import -window root "$shots/$1.png" 2>/dev/null || true; }; }
fail() { echo "FAIL: $*"; shot failed; echo "--- uqword's output"; cat "$work/log" 2>/dev/null; exit 1; }
wait_for() { # seconds, description, command...
    t=$1; what=$2; shift 2
    i=0
    until "$@" >/dev/null 2>&1; do
        i=$((i + 1)); [ $i -lt $((t * 4)) ] || fail "$what"; sleep 0.25
    done
}
window() { xdotool search --name "$1"; }

Xvfb :93 -noreset -screen 0 1280x800x24 >/dev/null 2>&1 &
sleep 1
"$build/uqword" "$notes/Index.md" >"$work/log" 2>&1 &
wait_for 20 "the window never opened" window "Index.md"
sleep 1
xdotool mousemove 500 600 click 1 key ctrl+Home
sleep 0.3

# 1. Alt+Return inside [[Packing list]] opens the note beside this one.
xdotool key Right Right Right Right Right Right Right Right alt+Return
wait_for 10 "Alt+Return on [[Packing list]] did not open that note" window "Packing list.md"

# 2. A link to a note that isn't there yet makes it, with its heading.
xdotool key ctrl+Tab
wait_for 5 "Ctrl+Tab did not go back to the first note" window "Index.md"
xdotool key ctrl+Home End Left Left Left Left alt+Return
wait_for 10 "Alt+Return on [[Places to eat]] did not open a new note" window "Places to eat.md"
[ "$(cat "$notes/Places to eat.md")" = "# Places to eat" ] || fail "the new note holds: $(cat "$notes/Places to eat.md")"
shot links-new-note

# 3. Find in folder: the words are found two folders down, and Enter opens the place.
xdotool key ctrl+shift+f
sleep 0.5
xdotool type 'umbrella'
sleep 1.5
shot links-find-in-folder
xdotool key Down Down Return
wait_for 10 "Enter on the second place found did not open days.txt" window "days.txt"
# The cursor is on the words: typing lands in front of them.
xdotool type 'X'
xdotool key ctrl+s
sleep 0.5
grep -q 'bring the Xumbrella' "$notes/plans/old/days.txt" || fail "the cursor was not on the words: $(cat "$notes/plans/old/days.txt")"
echo "links: ok"
