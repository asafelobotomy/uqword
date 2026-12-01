// Tests for the Lines menu's tools (qml/lines.js).
//   node --test 'tests/**/*.test.mjs'
import assert from "node:assert/strict";
import test from "node:test";

import { loadLogic } from "../uq/load-logic.mjs";

const L = loadLogic(new URL("../../qml/lines.js", import.meta.url));
const run = (e, text) => e === null ? text : text.slice(0, e.start) + e.text + text.slice(e.end);

test("sort: natural order, case ignored, whole text without a selection", () => {
  const t = "item 10\nItem 2\napple\nbanana\n";
  assert.equal(run(L.sortLines(t, 0, 0, false), t), "apple\nbanana\nItem 2\nitem 10\n");
  assert.equal(run(L.sortLines(t, 0, 0, true), t), "item 10\nItem 2\nbanana\napple\n");
  assert.equal(L.sortLines("a\nb", 0, 0, false), null, "already sorted: no edit");
});

test("sort only the touched lines; the selection covers the result", () => {
  const t = "keep\nc\nb\na\nkeep too";
  const s = t.indexOf("c"), e = t.indexOf("a\n") + 1;
  const edit = L.sortLines(t, s, e, false);
  assert.equal(run(edit, t), "keep\na\nb\nc\nkeep too");
  assert.equal(edit.selStart, s);
  assert.equal(edit.selEnd, s + "a\nb\nc".length);
});

test("unique, trim and blank lines", () => {
  assert.equal(run(L.uniqueLines("a\nb\na\nc\nb\n", 0, 0), "a\nb\na\nc\nb\n"), "a\nb\nc\n");
  assert.equal(run(L.trimLines("a  \nb\t\n  c ", 0, 0), "a  \nb\t\n  c "), "a\nb\n  c");
  assert.equal(run(L.dropBlankLines("a\n\n  \nb", 0, 0), "a\n\n  \nb"), "a\nb");
});

test("change case: selection, or the word at the cursor", () => {
  const t = "hello wide world";
  assert.equal(run(L.changeCase(t, 6, 6, "upper"), t), "hello WIDE world");
  assert.equal(run(L.changeCase(t, 0, t.length, "title"), t), "Hello Wide World");
  assert.equal(run(L.changeCase("ÉCOLE ok", 0, 5, "lower"), "ÉCOLE ok"), "école ok");
  assert.equal(L.changeCase("abc", 0, 3, "lower"), null);
  assert.equal(run(L.changeCase("don't stop", 2, 2, "upper"), "don't stop"), "DON'T stop");
});
