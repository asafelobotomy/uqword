// Tests for Vim keys (qml/vim.js, vimops.js, vimmotion.js): key sequences played on a text.
//   node --test 'tests/**/*.test.mjs'
import assert from "node:assert/strict";
import test from "node:test";

import { loadLogic } from "../uq/load-logic.mjs";

const V = loadLogic(new URL("../../qml/vim.js", import.meta.url));

/// Plays `keys` (a string; <Esc> <Enter> <BS> <C-r> spelled out) from `pos`, applying edits
/// the way VimKeys.qml does; insert-mode characters are typed in. Returns {t, p, st, cmds}.
function play(t, keys, pos = 0, st = V.initial()) {
  let p = pos;
  const cmds = [];
  const undo = [];
  for (const k of keys.match(/<[^>]+>|[\s\S]/g)) {
    const key = k.length > 1 ? k.slice(1, -1) : k;
    const r = V.key(st, t, p, key, "  ");
    st = r.st;
    if (r.handled === false) {
      if (key.length === 1) { t = t.slice(0, p) + key + t.slice(p); p++; }
      continue;
    }
    if (r.edit) {
      undo.push(t);
      t = t.slice(0, r.edit.start) + r.edit.text + t.slice(r.edit.end);
    }
    if (r.undo && undo.length) t = undo.pop();
    if (r.pos !== undefined) p = r.pos;
    if (r.cmd) cmds.push(r.cmd.name);
  }
  return { t, p, st, cmds };
}

test("motions: w b e 0 $ gg G j k with counts", () => {
  const t = "one two three\nfour five\n\nsix";
  assert.equal(play(t, "w").p, 4);
  assert.equal(play(t, "2w").p, 8);
  assert.equal(play(t, "e").p, 2);
  assert.equal(play(t, "$").p, 12);
  assert.equal(play(t, "w$b").p, 8);
  assert.equal(play(t, "G").p, t.indexOf("six"));
  assert.equal(play(t, "G2gg").p, t.indexOf("four"));
  assert.equal(play(t, "$j").p, t.indexOf("five") + 3, "j keeps to the line's last character");
  assert.equal(play(t, "jk").p, 0);
  assert.equal(play(t, "fe").p, 2);
  assert.equal(play(t, "fe;").p, 11);
});

test("delete, change and yank with motions and doubled", () => {
  const t = "alpha beta gamma\nsecond line\nthird";
  assert.equal(play(t, "dw").t, "beta gamma\nsecond line\nthird");
  assert.equal(play(t, "d2w").t, "gamma\nsecond line\nthird");
  assert.equal(play(t, "wD").t, "alpha \nsecond line\nthird");
  assert.equal(play(t, "dd").t, "second line\nthird");
  assert.equal(play(t, "2dd").t, "third");
  assert.equal(play(t, "Gdd").t, "alpha beta gamma\nsecond line", "the last line takes the break before it");
  const c = play(t, "cwomega<Esc>");
  assert.equal(c.t, "omega beta gamma\nsecond line\nthird");
  assert.equal(c.st.mode, "normal");
  assert.equal(play(t, "x").t, "lpha beta gamma\nsecond line\nthird");
  assert.equal(play(t, "3x").t, "ha beta gamma\nsecond line\nthird");
  assert.equal(play(t, "dt ").t, " beta gamma\nsecond line\nthird");
});

test("yank and put, by lines and by characters", () => {
  const t = "a\nb\nc";
  assert.equal(play(t, "yyp").t, "a\na\nb\nc");
  assert.equal(play(t, "yyP").t, "a\na\nb\nc");
  assert.equal(play(t, "Gyyp").t, "a\nb\nc\nc");
  assert.equal(play(t, "ddp").t, "b\na\nc");
  assert.equal(play("abc", "xp").t, "bac");
  assert.equal(play("one two", "yw$p").t, "one twoone ");
});

test("insert keys, o O, J, r, ~ and undo", () => {
  const t = "  if x:\n    y";
  assert.equal(play(t, "oz<Esc>").t, "  if x:\n  z\n    y", "o keeps the indent");
  assert.equal(play(t, "Oz<Esc>").t, "  z\n  if x:\n    y");
  assert.equal(play(t, "AB<Esc>").t, "  if x:B\n    y");
  assert.equal(play(t, "IB<Esc>").t, "  Bif x:\n    y");
  assert.equal(play(t, "J").t, "  if x: y");
  assert.equal(play("abc", "rX").t, "Xbc");
  assert.equal(play("abc", "~~").t, "ABc");
  assert.equal(play("abc", "xxu").t, "bc");
  assert.equal(play("hello", "gUiw").t, "hello", "text objects aren't supported: nothing happens");
  assert.equal(play("hello world", "gUw").t, "HELLO world");
});

test("visual and visual line", () => {
  const t = "one two\nthree\nfour";
  assert.equal(play(t, "vlld").t, " two\nthree\nfour");
  assert.equal(play(t, "Vjd").t, "four");
  assert.equal(play(t, "Vj>").t, "  one two\n  three\nfour");
  assert.equal(play(t, "veU").t, "ONE two\nthree\nfour");
  const y = play(t, "Vy");
  assert.equal(y.st.mode, "normal");
  assert.equal(y.st.reg.text, "one two\n");
});

test("search and the : line", () => {
  const t = "cat dog cat\nbird cat";
  assert.equal(play(t, "/cat<Enter>").p, 8);
  assert.equal(play(t, "/cat<Enter>n").p, t.lastIndexOf("cat"));
  assert.equal(play(t, "/cat<Enter>N").p, 0);
  assert.equal(play(t, "*").p, 8);
  assert.equal(play(t, ":2<Enter>").p, t.indexOf("bird"));
  assert.equal(play(t, ":s/cat/fox/<Enter>").t, "fox dog cat\nbird cat");
  assert.equal(play(t, ":%s/cat/fox/g<Enter>").t, "fox dog fox\nbird fox");
  assert.deepEqual(play(t, ":w<Enter>:wq<Enter>:q!<Enter>").cmds, ["save", "saveClose", "closeForce"]);
  assert.equal(play(t, ":nope<Enter>").st.msg, "Not a command: nope");
  assert.equal(V.modeText(play(t, ":wr").st), ":wr");
  assert.equal(V.modeText(play(t, "2d").st), "NORMAL  2d");
  assert.equal(V.modeText(play(t, "i").st), "-- INSERT --");
});

const N = loadLogic(new URL("../../qml/nano.js", import.meta.url));
const run = (e, t) => e ? t.slice(0, e.start) + e.text + t.slice(e.end) : t;

test("nano: Ctrl+K cuts lines into one buffer, Ctrl+U pastes them", () => {
  const t = "a\nb\nc\n";
  const one = N.cut(t, 0, 0, "", false, false);
  assert.equal(run(one.edit, t), "b\nc\n");
  const t2 = run(one.edit, t);
  const two = N.cut(t2, 0, 0, one.buf, true, false);
  assert.equal(two.buf, "a\nb\n");
  const t3 = run(two.edit, t2);
  assert.equal(run(N.paste(t3, 1, two.buf).edit, t3), "a\nb\nc\n");
  assert.equal(N.cut("x y", 0, 1, "", false, true).buf, "x", "Alt+6 on a selection copies it");
  assert.equal(N.paste("ab", 1, ""), null);
});
