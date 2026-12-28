#!/bin/sh
# Spell check: F7 goes to the next misspelt word and offers other spellings, picking one replaces
# the word, "Add to the dictionary" is remembered, code is left alone, and the setting turns it
# off. The dictionary is a tiny one made here (DICPATH), so none needs to be installed.
# Needs: xorg-server-xvfb, xdotool, imagemagick.
#
#   sh tests/gui/spell.sh BUILD_DIR [SHOTS_DIR]
set -eu
build=${1:?usage: spell.sh BUILD_DIR [SHOTS_DIR]}
shots=${2:-}
work=$(mktemp -d)
trap 'kill $(jobs -p) 2>/dev/null || true; rm -rf "$work"' EXIT

export HOME="$work/home" XDG_CONFIG_HOME="$work/home/.config" XDG_STATE_HOME="$work/home/.local/state"
export XDG_RUNTIME_DIR="$work/rt" XDG_CACHE_HOME="$work/home/.cache" DICPATH="$work/dict"
export DISPLAY=:95 QT_QPA_PLATFORM=xcb QT_FORCE_STDERR_LOGGING=1 QT_QUICK_BACKEND=software LC_ALL=C.UTF-8
mkdir -p "$HOME" "$XDG_RUNTIME_DIR" "$DICPATH"
chmod 700 "$XDG_RUNTIME_DIR"
printf 'SET UTF-8\nTRY esianrtolcdugmphbyfvkwz\n' > "$DICPATH/xx_XX.aff"
printf '%s\n' 12 dear ann received your letter about the fence run and yours bob > "$DICPATH/xx_XX.dic"
printf 'Dear Ann,\n\nRun `teh code` and [[Fense notes]]. I recieved your letter about the fense.\n\nYours, Bob\n' > "$work/letter.md"
printf 'int recieved = fense;\n' > "$work/code.c"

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
said() { grep -q "spell: $1" "$work/log"; }
open() { # file: a fresh window with it, text focused, cursor at the start
    "$build/uqword" "$1" >"$work/log" 2>&1 &
    app=$!
    wait_for 20 "the window with $(basename "$1") never opened" window "$(basename "$1")"
    sleep 1
    xdotool mousemove 600 500 click 1 key ctrl+Home
    sleep 0.3
}
close() { kill "$app" 2>/dev/null || true; wait "$app" 2>/dev/null || true; }

Xvfb :95 -noreset -screen 0 1280x800x24 >/dev/null 2>&1 &
sleep 1
"$build/uqword" config set spell_language xx_XX >/dev/null

# 1. Markdown: code and [[links]] are passed over; F7 stops at "recieved" and offers "received".
open "$work/letter.md"
xdotool key F7; sleep 1
shot spell-menu
xdotool key Down Return; sleep 0.5
xdotool key ctrl+s; sleep 0.5
grep -q 'I received your letter' "$work/letter.md" || fail "picking the first spelling did not replace the word: $(sed -n 3p "$work/letter.md")"
grep -q '`teh code` and \[\[Fense notes\]\]' "$work/letter.md" || fail "code or a link was changed"

# 2. The next one is "fense": added to the dictionary (the menu's last entry), so nothing is left.
xdotool key F7; sleep 1
xdotool key Down Down Return; sleep 0.5
grep -qx 'fense' "$XDG_CONFIG_HOME/uqword/words.txt" || fail "the learnt word is not in words.txt"
xdotool key F7
wait_for 5 "after learning the last word F7 still found a mistake" said "No spelling mistakes found"
shot spell-clean
close

# 3. Code is not checked.
open "$work/code.c"
xdotool key F7
wait_for 5 "F7 in code did not say that spell check is for text" said "Spell check is for text, not code"
close

# 4. Off in the settings: nothing is offered.
"$build/uqword" config set spell_check false >/dev/null
printf 'I recieved it.\n' > "$work/off.txt"
open "$work/off.txt"
xdotool key F7
wait_for 5 "F7 with spell check off did not say so" said "Spell check is off"
close
echo "spell: ok"
