// The shortcuts list (qml/KeysHelp.qml) names every key that qml/Shortcuts.qml gives the window.
import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

const root = new URL("../../qml/", import.meta.url);
const keys = readFileSync(new URL("Shortcuts.qml", root), "utf8");
const help = readFileSync(new URL("KeysHelp.qml", root), "utf8");

// What Qt's standard keys are on Linux.
const standard = {
    New: "Ctrl+N", Open: "Ctrl+O", Save: "Ctrl+S", Quit: "Ctrl+Q", Find: "Ctrl+F", Replace: "Ctrl+H",
    FindNext: "F3", FindPrevious: "Shift+F3", ZoomIn: "Ctrl++", ZoomOut: "Ctrl+-", Bold: "Ctrl+B",
    Italic: "Ctrl+I", Underline: "Ctrl+U", Print: "Ctrl+P",
};
// Second spellings of a key that is already listed.
const same = { "Ctrl+=": "Ctrl++" };

function bound() {
    const out = new Set();
    for (const m of keys.matchAll(/sequences:\s*(.*?)(?:;|$)/gm)) {
        for (const q of m[1].matchAll(/"([^"]+)"|StandardKey\.(\w+)/g)) {
            const k = q[1] || standard[q[2]];
            assert.ok(k, `StandardKey.${q[2]} has no entry in this test`);
            out.add(same[k] || k);
        }
    }
    return out;
}
function listed() {
    const out = new Set();
    for (const m of help.matchAll(/\["([^"]+)",\s*qsTr\(/g))
        for (const k of m[1].split("  "))
            out.add(k);
    return out;
}

test("every window key is in the shortcuts list", () => {
    const shown = listed();
    const missing = [...bound()].filter(k => !shown.has(k));
    assert.deepEqual(missing, []);
});

test("the shortcuts list names no key the window doesn't have", () => {
    const real = bound();
    // Keys and clicks the editor takes itself while there are several cursors (qml/MoreKeys.qml).
    const more = readFileSync(new URL("MoreKeys.qml", root), "utf8") + readFileSync(new URL("EditorView.qml", root), "utf8");
    assert.match(more, /Qt\.Key_Escape/);
    assert.match(more, /Qt\.AltModifier/);
    const inEditor = new Set(["Alt+Click", "Esc"]);
    const extra = [...listed()].filter(k => !real.has(k) && !inEditor.has(k));
    assert.deepEqual(extra, []);
});
