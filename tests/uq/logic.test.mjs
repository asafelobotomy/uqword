// Tests for uQword's uQ Settings page (uq/pages/uqword/): logic.js and the manifest.
//   node --test 'tests/**/*.test.mjs'
import assert from "node:assert/strict";
import { readFileSync, readdirSync } from "node:fs";
import { dirname, join } from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

import { loadLogic } from "./load-logic.mjs";
import { parseToml } from "./toml-lite.mjs";

const here = dirname(fileURLToPath(import.meta.url));
const pageDir = join(here, "..", "..", "uq", "pages", "uqword");
const L = loadLogic(join(pageDir, "logic.js"));
const manifest = parseToml(readFileSync(join(pageDir, "page.toml"), "utf8"));
const qml = readdirSync(pageDir).filter((f) => f.endsWith(".qml"))
  .map((f) => readFileSync(join(pageDir, f), "utf8")).join("\n");

test("manifest: uq_api 2, every command used, every arg pattern anchored", () => {
  assert.equal(manifest.uq_api, 2);
  assert.equal(manifest.id, "uqword");
  for (const c of manifest.command) {
    assert.ok(c.argv[0] === "/usr/bin/uqword", c.id);
    assert.ok(qml.includes(`"${c.id}"`), `${c.id} is used by the page`);
    for (const a of c.args || [])
      assert.match(a.pattern, /^\^.*\$$/, `${c.id}.${a.name}`);
  }
  for (const s of manifest.setting)
    assert.ok(qml.includes(`settingId: "${s.id}"`) || qml.includes(`key: "${s.id}"`), `setting ${s.id} has a row`);
});

test("manifest: the key pattern names every key the page sets", () => {
  const set = manifest.command.find((c) => c.id === "config-set");
  const key = new RegExp(set.args[0].pattern);
  for (const m of qml.matchAll(/key: "([a-z_]+)"/g))
    assert.ok(key.test(m[1]), m[1]);
});

test("manifest: the value pattern takes what the page sends and nothing that starts with -", () => {
  const set = manifest.command.find((c) => c.id === "config-set");
  const value = new RegExp(set.args[1].pattern);
  for (const ok of ["true", "false", ...L.WRAP, ...L.INDENT, ...L.TAB_WIDTHS, ...L.AUTOSAVE, ...L.STARTUP, ...L.KEYS, "~/Notes", "/data/My Notes"])
    assert.ok(value.test(ok), ok);
  for (const bad of ["-rf", "3", "on;rm", "relative/dir", "~/a\nb"])
    assert.ok(!value.test(bad), bad);
});

test("parseConfig", () => {
  const ok = L.parseConfig({ code: 0, output: { settings: [{ key: "line_numbers", value: true }, { key: "indent", value: "tabs" }] } });
  assert.equal(ok.ok, true);
  assert.deepEqual(ok.values, { line_numbers: true, indent: "tabs" });
  assert.equal(L.parseConfig({ error: "timed out" }).error, "timed out");
  assert.equal(L.parseConfig({ code: 0, output: {} }).ok, false);
  assert.equal(L.parseConfig({ code: 0, output: null }).ok, false);
});

test("parseDefault", () => {
  const out = (o) => L.parseDefault({ code: 0, output: Object.assign({ desktop_id: "io.github.asafelobotomy.uqword.desktop", types: 47 }, o) });
  assert.equal(out({ default: true, ours: 47 }).summary, "uQword opens your text, code and Markdown files.");
  assert.equal(out({ default: false, ours: 0, text: "org.kde.kwrite.desktop", markdown: "" }).summary,
               "Text opens in KWrite, Markdown in nothing.");
  assert.equal(out({ default: false, ours: 2, text: "io.github.asafelobotomy.uqword.desktop", markdown: "org.kde.marknote.desktop" }).summary,
               "uQword opens 2 of 47 kinds of file. Text opens in uQword, Markdown in Marknote.");
  assert.equal(L.parseDefault({ error: "x" }).ok, false);
  assert.equal(L.prettyApp("com.example.Editor.desktop"), "Editor");
});

test("choices and input cleaning", () => {
  assert.equal(L.indexOf(L.WRAP, "off"), 2);
  assert.equal(L.indexOf(L.TAB_WIDTHS, 8), 2);
  assert.equal(L.indexOf(L.WRAP, undefined), 0);
  assert.equal(L.WRAP.length, L.WRAP_LABELS.length);
  assert.equal(L.AUTOSAVE.length, L.AUTOSAVE_LABELS.length);
  assert.equal(L.STARTUP.length, L.STARTUP_LABELS.length);
  assert.equal(L.INDENT.length, L.INDENT_LABELS.length);
  assert.equal(L.cleanFolder("~/Notes/"), "~/Notes");
  assert.equal(L.cleanFolder("/data/My Notes"), "/data/My Notes");
  assert.equal(L.cleanFolder("Notes"), null);
  assert.equal(L.cleanFolder("~/../etc"), null);
  assert.equal(L.cleanFolder("~"), null);
  assert.equal(L.boolArg(false), "false");
});

test("failure and notes summary", () => {
  assert.equal(L.failure({ code: 2, error: "exit 2: uqword: tab_width is one of 2, 4, 8" }), "tab_width is one of 2, 4, 8");
  assert.equal(L.failure({ error: "Cancelled", cancelled: true }), "");
  assert.equal(L.notesSummary({ code: 0, output: { notes: [{ title: "Groceries" }, { title: "Ideas" }] } }, "~/Notes"),
               "2 notes in ~/Notes. Newest: Groceries.");
  assert.equal(L.notesSummary({ code: 0, output: { notes: [{ name: "a.md" }] } }, "~/Notes"), "1 note in ~/Notes. Newest: a.md.");
  assert.match(L.notesSummary({ code: 0, output: { notes: [] } }, "~/Notes"), /^No notes in ~\/Notes yet\./);
  assert.equal(L.notesSummary({ error: "x" }, "~/Notes"), "");
});

test("changed names the default of each row that isn't at it", () => {
  const settings = [
    { key: "indent", value: "tabs", default: "spaces" },
    { key: "font_family", value: "x", default: "y" },
    { key: "other", value: true, default: true },
  ];
  assert.deepEqual({ ...L.changed(settings) }, { indent: "Spaces" });
  assert.deepEqual({ ...L.changed([]) }, {});
});
