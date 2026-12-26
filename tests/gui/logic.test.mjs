// Tests for the window's pure helpers (qml/logic.js, qml/markdown.js).
//   node --test 'tests/**/*.test.mjs'
import assert from "node:assert/strict";
import { dirname, join } from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

import { loadLogic } from "../uq/load-logic.mjs";

const here = dirname(fileURLToPath(import.meta.url));
const cache = new Map();
const L = loadLogic(join(here, "..", "..", "qml", "logic.js"), cache);
const M = loadLogic(join(here, "..", "..", "qml", "markdown.js"), cache);

/// Applies an edit the way the window does.
const apply = (text, e) => text.slice(0, e.start) + e.text + text.slice(e.end);

test("linesOf takes whole lines, not the line a selection ends at the start of", () => {
  const t = "one\ntwo\nthree";
  assert.deepEqual(L.linesOf(t, 1, 5), { start: 0, end: 7, text: "one\ntwo" });
  assert.deepEqual(L.linesOf(t, 0, 4), { start: 0, end: 3, text: "one" });
  assert.deepEqual(L.linesOf(t, 9, 9), { start: 8, end: 13, text: "three" });
});

test("indent and outdent keep the selection on the same text", () => {
  const t = "a\n  b\n\nc";
  const e = L.indentLines(t, 0, t.length, "  ", false);
  assert.equal(apply(t, e), "  a\n    b\n\n  c");
  assert.equal(e.selStart, 2);
  const o = L.indentLines(apply(t, e), 0, 14, "  ", true);
  assert.equal(apply(apply(t, e), o), t);
  assert.equal(apply("\tx", L.indentLines("\tx", 0, 0, "\t", true)), "x");
  assert.equal(L.indentUnit(false, 4), "    ");
  assert.equal(L.indentUnit(true, 4), "\t");
});

test("toggleComment adds at the common indent and takes it off again", () => {
  const t = "  if (x)\n    y();\n\n  z();";
  const on = apply(t, L.toggleComment(t, 0, t.length, "//"));
  assert.equal(on, "  // if (x)\n  //   y();\n\n  // z();");
  assert.equal(apply(on, L.toggleComment(on, 0, on.length, "//")), t);
  assert.equal(L.toggleComment(t, 0, 1, ""), null);
});

test("newline keeps the indent, adds one after a bracket, carries Markdown lists", () => {
  assert.equal(L.newline("    x", 5, true, "    ", false).text, "\n    ");
  assert.equal(L.newline("f() {", 5, true, "  ", false).text, "\n  ");
  assert.equal(L.newline("x", 1, false, "  ", false).text, "\n");
  assert.equal(L.newline("- item", 6, true, "  ", true).text, "\n- ");
  assert.equal(L.newline("  9. nine", 9, true, "  ", true).text, "\n  10. ");
  assert.equal(L.newline("- [x] done", 10, true, "  ", true).text, "\n- [ ] ");
  assert.equal(L.newline("> quote", 7, true, "  ", true).text, "\n> ");
  const end = L.newline("a\n- ", 4, true, "  ", true);
  assert.equal(apply("a\n- ", end), "a\n");
});

test("autoPair closes brackets and quotes only where it helps", () => {
  assert.deepEqual(L.autoPair("", 0, 0, "("), { start: 0, end: 0, text: "()", selStart: 1, selEnd: 1 });
  assert.equal(L.autoPair("abc", 0, 0, "("), null);
  assert.equal(L.autoPair("it", 2, 2, "'"), null);
  assert.equal(apply("say hi", L.autoPair("say hi", 4, 6, "\"")), "say \"hi\"");
  assert.equal(L.autoPair("x", 0, 0, "a"), null);
  assert.ok(L.skipsClose("()", 1, ")"));
  assert.ok(!L.skipsClose("(x", 1, ")"));
  assert.ok(L.deletesPair("[]", 1));
  assert.ok(!L.deletesPair("[x", 1));
});

test("wrap formats the word at the cursor and unwraps again", () => {
  const t = "make this bold";
  const b = M.wrap(t, 6, 6, "**");
  assert.equal(apply(t, b), "make **this** bold");
  assert.deepEqual([b.selStart, b.selEnd], [7, 11]);
  const back = M.wrap(apply(t, b), b.selStart, b.selEnd, "**");
  assert.equal(apply(apply(t, b), back), t);
  assert.equal(apply("x *y* z", M.wrap("x *y* z", 2, 5, "*")), "x y z");
  assert.equal(apply("", M.wrap("", 0, 0, "`")), "``");
});

test("prefixLines sets, numbers and removes line prefixes", () => {
  const t = "one\ntwo";
  assert.equal(apply(t, M.prefixLines(t, 0, 7, "- ")), "- one\n- two");
  assert.equal(apply(t, M.prefixLines(t, 0, 7, "1. ")), "1. one\n2. two");
  assert.equal(apply("- a\n- b", M.prefixLines("- a\n- b", 0, 7, "- ")), "a\nb");
  assert.equal(apply("## T", M.prefixLines("## T", 2, 2, "# ")), "# T");
  assert.equal(apply("# T", M.prefixLines("# T", 2, 2, "# ")), "T");
  assert.equal(apply("- x", M.prefixLines("- x", 0, 0, "- [ ] ")), "- [ ] x");
  assert.equal(M.headingLevel("a\n### b", 3), 3);
  assert.equal(M.headingLevel("plain", 0), 0);
});

test("link, code block, table, rule and checkboxes", () => {
  const l = M.link("see docs", 4, 8);
  assert.equal(apply("see docs", l), "see [docs](url)");
  assert.equal(apply("see docs", l).slice(l.selStart, l.selEnd), "url");
  assert.equal(apply("x\ny", M.codeBlock("x\ny", 0, 3)), "```\nx\ny\n```");
  assert.match(apply("", M.table("", 0)), /^\| Column \| Column \|\n\| --- \| --- \|/);
  assert.equal(apply("a", M.rule("a", 0)), "a\n\n---\n");
  assert.equal(apply("- [ ] task", M.toggleCheck("- [ ] task", 3)), "- [x] task");
  assert.equal(apply("- [x] task", M.toggleCheck("- [x] task", 3)), "- [ ] task");
  assert.equal(M.toggleCheck("plain", 0), null);
});

test("duplicate, delete and move lines", () => {
  const t = "a\nb\nc";
  assert.equal(apply(t, L.duplicateLines(t, 2, 2)), "a\nb\nb\nc");
  assert.equal(L.duplicateLines(t, 2, 2).selStart, 4);
  assert.equal(apply(t, L.deleteLines(t, 2, 2)), "a\nc");
  assert.equal(apply(t, L.deleteLines(t, 4, 4)), "a\nb");
  assert.equal(apply("x", L.deleteLines("x", 0, 0)), "");
  const up = L.moveLines(t, 2, 2, -1);
  assert.equal(apply(t, up), "b\na\nc");
  assert.equal(up.selStart, 0);
  const down = L.moveLines(t, 2, 2, 1);
  assert.equal(apply(t, down), "a\nc\nb");
  assert.equal(down.selStart, 4);
  assert.equal(L.moveLines(t, 0, 0, -1), null);
  assert.equal(L.moveLines(t, 4, 4, 1), null);
});

test("titles, positions, counts and names", () => {
  assert.equal(L.windowTitle(null), "uQword");
  assert.equal(L.windowTitle({ name: "a.md", modified: true }), "• a.md — uQword");
  assert.equal(L.position(0, 4, 0), "Ln 1, Col 5");
  assert.equal(L.position(9, 0, 12), "Ln 10, Col 1 (12 selected)");
  assert.equal(L.counts("one two\nthree"), "3 words · 13 characters");
  assert.equal(L.counts(""), "0 words · 0 characters");
  assert.equal(L.untitledName([]), "Untitled");
  assert.equal(L.untitledName(["Untitled", "Untitled 2"]), "Untitled 3");
  assert.equal(L.suggestName("# Shopping: list\nmilk", true), "Shopping list.md");
  assert.equal(L.suggestName("", false), "Untitled.txt");
});

test("ago reads like a person would say it", () => {
  const now = new Date(2026, 11, 1, 12, 0, 0).getTime();
  assert.equal(L.ago(now - 10000, now), "just now");
  assert.equal(L.ago(now - 5 * 60000, now), "5 min ago");
  assert.equal(L.ago(now - 3 * 3600000, now), "3 h ago");
  assert.equal(L.ago(new Date(2026, 10, 30, 20).getTime(), now), "yesterday");
  assert.equal(L.ago(new Date(2026, 10, 12).getTime(), now), "12 Nov");
  assert.equal(L.ago(new Date(2025, 10, 12).getTime(), now), "12 Nov 2025");
});

test("the preview opens only web and mail links", () => {
  for (const ok of ["https://example.org/a", "HTTP://example.org", "mailto:a@example.org"])
    assert.equal(M.safeLink(ok), true, ok);
  for (const no of ["file:///etc/passwd", "/home/me/x.desktop", "javascript:alert(1)", "smb://host/x", "ssh://h", "", null, "notes.md"])
    assert.equal(M.safeLink(no), false, String(no));
});

test("the preview never fetches a picture from the network", () => {
  const p = M.previewSource;
  assert.equal(p("a ![cat](https://t.example/p.png) b"), "a [cat](https://t.example/p.png) b");
  assert.equal(p("![](http://t.example/p.png \"t\")"), "[picture](http://t.example/p.png)");
  assert.equal(p("![x](<//t.example/p.png>)"), "[x](//t.example/p.png)");
  assert.equal(p("![x](smb://host/share/p.png)"), "[x](smb://host/share/p.png)");
  assert.equal(p('see <img alt="x" src="https://t.example/p.png" width=1>'), "see [picture](https://t.example/p.png)");
  assert.equal(p("<IMG SRC=https://t.example/p.png>"), "[picture](https://t.example/p.png)");
  assert.equal(p("![logo][l]\n\n[l]: https://t.example/p.png"), "[logo][l]\n\n[l]: https://t.example/p.png");
  assert.equal(p("![Logo]\n\n[logo]: https://t.example/p.png"), "[Logo]\n\n[logo]: https://t.example/p.png");
  assert.equal(p("![logo][]\n\n[logo]: <https://t.example/p.png>"), "[logo][logo]\n\n[logo]: <https://t.example/p.png>");
  // pictures on this computer stay, and so does a ``` block
  for (const keep of ["![a](pics/a.png)", "![a](/home/me/a.png)", "![a](file:///home/me/a.png)", "![a](data:image/png;base64,AAAA)",
                      '<img src="pics/a.png">', "![a][l]\n\n[l]: pics/a.png", "```\n![cat](https://t.example/p.png)\n```", "plain [link](https://example.org)"])
    assert.equal(p(keep), keep);
  assert.equal(p("```\ncode\n```\n![c](https://t.example/p.png)"), "```\ncode\n```\n[c](https://t.example/p.png)");
});

test("[[links]] between notes become links the preview can follow", () => {
  const p = M.previewSource;
  assert.equal(p("see [[Shopping list]]."), "see [Shopping list](note:Shopping%20list).");
  assert.equal(p("[[Trip|our trip]] and [[Plan#Costs]]"), "[our trip](note:Trip) and [Plan](note:Plan)");
  assert.equal(p("```\n[[not a link]]\n```"), "```\n[[not a link]]\n```");
  assert.equal(p("[[]] and [[a\nb]]"), "[[]] and [[a\nb]]");
  assert.equal(M.noteOf("note:Shopping%20list"), "Shopping list");
  assert.equal(M.noteOf("https://example.org"), "");
  assert.equal(M.noteOf("note:%E0%A4%A"), "");
  assert.equal(M.safeLink("note:x"), false);
});
