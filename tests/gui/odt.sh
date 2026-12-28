#!/bin/sh
# An .odt from another program that holds what uQword can't keep (here a picture and a footnote,
# written by LibreOffice: data/report.odt) is not saved over until that is agreed to: Ctrl+S
# leaves the file as it was and a bar offers "Save a copy…" and "Save here anyway". One with only
# text (data/plain.odt) saves at once.
# Needs: xorg-server-xvfb, xdotool, imagemagick (for the pictures).
#
#   sh tests/gui/odt.sh BUILD_DIR [SHOTS_DIR]
set -eu
build=${1:?usage: odt.sh BUILD_DIR [SHOTS_DIR]}
shots=${2:-}
data=$(dirname "$0")/data
work=$(mktemp -d)
trap 'kill $(jobs -p) 2>/dev/null || true; rm -rf "$work"' EXIT

export HOME="$work/home" XDG_CONFIG_HOME="$work/home/.config" XDG_STATE_HOME="$work/home/.local/state"
export XDG_RUNTIME_DIR="$work/rt" XDG_CACHE_HOME="$work/home/.cache"
export DISPLAY=:95 QT_QPA_PLATFORM=xcb QT_FORCE_STDERR_LOGGING=1 QT_QUICK_BACKEND=software LC_ALL=C.UTF-8
mkdir -p "$HOME" "$XDG_RUNTIME_DIR"
chmod 700 "$XDG_RUNTIME_DIR"
cp "$data/report.odt" "$data/plain.odt" "$work/"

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
changed() { ! cmp -s "$1" "$2"; }

Xvfb :95 -noreset -screen 0 1280x800x24 >/dev/null 2>&1 &
sleep 1

# 1. Ctrl+S on the file with a picture and a footnote writes nothing.
"$build/uqword" "$work/report.odt" >"$work/log1" 2>&1 &
pid=$!
wait_for 15 "the window opens" window "report.odt"
sleep 1
xdotool mousemove 400 400 click 1
sleep 0.3
xdotool type --delay 20 " edited"
sleep 0.3
xdotool key ctrl+s
sleep 1
shot odt-warning
changed "$work/report.odt" "$data/report.odt" && fail "Ctrl+S wrote over the file before the choice was made"
echo "ok: the file with a picture and a footnote was not saved over"

# 2. "Save here anyway" (the right-hand button of the bar), then Ctrl+S, writes it.
xdotool mousemove 1094 70 click 1
sleep 0.5
xdotool mousemove 400 400 click 1
xdotool key ctrl+s
wait_for 5 "the file is saved after Save here anyway" changed "$work/report.odt" "$data/report.odt"
echo "ok: it was saved once that was chosen"
kill $pid
wait $pid 2>/dev/null || true

# 3. A file with only text saves at once.
"$build/uqword" "$work/plain.odt" >"$work/log2" 2>&1 &
pid=$!
wait_for 15 "the window opens" window "plain.odt"
sleep 1
xdotool mousemove 400 400 click 1
sleep 0.3
xdotool type --delay 20 " edited"
sleep 0.3
xdotool key ctrl+s
wait_for 5 "the plain file is saved" changed "$work/plain.odt" "$data/plain.odt"
kill $pid
echo "ok: a file with only text saved at once"

if grep -E "ReferenceError|TypeError|Unable to assign|is not a type|is not installed|Cannot read property" "$work"/log*; then
    fail "QML errors in the log"
fi
echo "odt test passed"
