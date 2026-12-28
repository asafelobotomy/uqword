#!/bin/sh
# Several cursors: Ctrl+Alt+Down adds one on the next line, Ctrl+Shift+D one on the next place
# the selected word stands, Alt+click one where you click; typing, Backspace and End act at all
# of them, one Ctrl+Z takes it all back, and Esc goes back to one.
# Needs: xorg-server-xvfb, xdotool, imagemagick.
#
#   sh tests/gui/cursors.sh BUILD_DIR [SHOTS_DIR]
set -eu
build=${1:?usage: cursors.sh BUILD_DIR [SHOTS_DIR]}
shots=${2:-}
work=$(mktemp -d)
trap 'kill $(jobs -p) 2>/dev/null || true; rm -rf "$work"' EXIT

export HOME="$work/home" XDG_CONFIG_HOME="$work/home/.config" XDG_STATE_HOME="$work/home/.local/state"
export XDG_RUNTIME_DIR="$work/rt" XDG_CACHE_HOME="$work/home/.cache"
export DISPLAY=:94 QT_QPA_PLATFORM=xcb QT_FORCE_STDERR_LOGGING=1 QT_QUICK_BACKEND=software LC_ALL=C.UTF-8
mkdir -p "$HOME" "$XDG_RUNTIME_DIR"
chmod 700 "$XDG_RUNTIME_DIR"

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
open() { # file: a fresh window with it, text focused, cursor at the start
    "$build/uqword" "$1" >"$work/log" 2>&1 &
    app=$!
    wait_for 20 "the window with $(basename "$1") never opened" window "$(basename "$1")"
    sleep 1
    xdotool mousemove 600 500 click 1 key ctrl+Home
    sleep 0.3
}
close() { kill "$app" 2>/dev/null || true; wait "$app" 2>/dev/null || true; }
saved() { xdotool key ctrl+s; sleep 0.5; cat "$1"; }
expect() { # file, wanted text, what went wrong
    got=$(saved "$1")
    [ "$got" = "$2" ] || fail "$3: got '$got'"
}

Xvfb :94 -noreset -screen 0 1280x800x24 >/dev/null 2>&1 &
sleep 1

# 1. A cursor on each of three lines: typing, End, Backspace and Esc.
printf 'apple\napple\napple\n' > "$work/list.txt"
open "$work/list.txt"
xdotool key ctrl+alt+Down ctrl+alt+Down
sleep 0.3
xdotool type -- '- '
sleep 0.3
shot cursors-lines
expect "$work/list.txt" "- apple
- apple
- apple" "typing with three cursors"
xdotool key End; xdotool type 's!'; xdotool key BackSpace
expect "$work/list.txt" "- apples
- apples
- apples" "End, typing and Backspace with three cursors"
xdotool key ctrl+z
expect "$work/list.txt" "- apples!
- apples!
- apples!" "one Ctrl+Z did not take back the Backspace at every cursor"
xdotool key Escape; xdotool type '?'
expect "$work/list.txt" "- apples!?
- apples!
- apples!" "after Esc there was not one cursor"
close

# 2. Ctrl+Shift+D: the word, then each next place it stands; typing replaces them all.
printf 'cat dog cat bird\ncatalogue cat\n' > "$work/pets.txt"
open "$work/pets.txt"
xdotool key ctrl+shift+d ctrl+shift+d ctrl+shift+d ctrl+shift+d
sleep 0.3
shot cursors-words
xdotool type 'fox'
expect "$work/pets.txt" "fox dog fox bird
foxalogue fox" "typing over every selected place"
xdotool key ctrl+z
expect "$work/pets.txt" "cat dog cat bird
catalogue cat" "one Ctrl+Z did not bring every word back"
close

# 3. Alt+click: one more cursor where the click is; a plain click goes back to one.
printf 'one\ntwo\nthree\n' > "$work/click.txt"
open "$work/click.txt"
eval "$(xdotool search --name click.txt | head -n 1 | xargs xdotool getwindowgeometry --shell)"
xdotool mousemove $((X + 300)) $((Y + 60)) click 1     # the end of line 1
xdotool keydown alt mousemove $((X + 300)) $((Y + 74)) click 1 keyup alt
sleep 0.3
xdotool type '.'
shot cursors-click
got=$(saved "$work/click.txt" | grep -c '\.$' || true)
[ "$got" = 2 ] || fail "Alt+click did not make a second cursor: $(cat "$work/click.txt")"
xdotool mousemove $((X + 300)) $((Y + 60)) click 1
xdotool type ';'
got=$(saved "$work/click.txt" | grep -c ';' || true)
[ "$got" = 1 ] || fail "a plain click did not go back to one cursor: $(cat "$work/click.txt")"
close
echo "cursors: ok"
