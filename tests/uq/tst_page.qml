// uQword's uQ Settings page against the stub org.uq.settings module and a fake ctx:
//   QT_QPA_PLATFORM=offscreen qmltestrunner -import tests/uq/stub -input tests/uq/tst_page.qml
import QtQuick
import QtTest

Item {
    id: root
    width: 900
    height: 900

    readonly property url pageUrl: Qt.resolvedUrl("../../uq/pages/uqword/Page.qml")

    property var answers: ({
                config: { code: 0, output: { settings: [
                            { key: "word_wrap", value: "auto" }, { key: "line_numbers", value: true },
                            { key: "highlight_line", value: true }, { key: "markdown_preview", value: true },
                            { key: "indent", value: "spaces" }, { key: "tab_width", value: "8" },
                            { key: "auto_indent", value: true }, { key: "auto_pairs", value: true },
                            { key: "trim_trailing", value: false }, { key: "final_newline", value: true },
                            { key: "autosave", value: "off" }, { key: "startup", value: "previous" }, { key: "notes", value: "~/Documents/Notes" }] } },
                "default-status": { code: 0, output: { desktop_id: "io.github.asafelobotomy.uqword.desktop",
                                    types: 47, ours: 0, default: false, text: "org.kde.kwrite.desktop",
                                    markdown: "org.kde.marknote.desktop" } },
                notes: { code: 0, output: { folder: "~/Documents/Notes", notes: [{ title: "Groceries" }] } },
                "config-set": { code: 0, output: "ok" },
                "config-reset": { code: 0, output: "ok" },
                "default-set": { code: 0, output: { default: true } }
            })

    FakeContext {
        id: fake
        confirmed: ["default-set"]
        commands: root.answers
    }

    Loader {
        id: loader
        anchors.fill: parent
    }

    function find(item, pred) {
        if (pred(item))
            return item;
        for (let i = 0; i < item.children.length; ++i) {
            const hit = find(item.children[i], pred);
            if (hit)
                return hit;
        }
        if (item.contentItem && item.contentItem !== item) {
            const hit = find(item.contentItem, pred);
            if (hit)
                return hit;
        }
        return null;
    }
    function label(text) { return find(loader.item, i => i.text === text && i.hasOwnProperty("wrapMode")); }
    function row(id) { return find(loader.item, i => i.settingId === id); }
    function button(text) { return find(loader.item, i => i.text === text && i.hasOwnProperty("checkable")); }
    function combo(id) { return find(row(id), i => i.hasOwnProperty("currentIndex") && i.hasOwnProperty("displayText")); }
    function setCall() { return fake.calls.find(c => c[0] === "run" && c[1] === "config-set"); }

    TestCase {
        name: "UqwordPage"
        when: windowShown

        function init() {
            fake.commands = root.answers;
            fake.calls = [];
            loader.source = "";
            loader.source = root.pageUrl;
            verify(loader.status === Loader.Ready, "the page loads");
            loader.item.ctx = fake.ctx;
        }

        function test_marks_what_was_changed_and_puts_it_back() {
            fake.commands = Object.assign({}, root.answers, { config: { code: 0, output: { settings: [
                            { key: "indent", value: "tabs", default: "spaces" }] } } });
            fake.calls = [];
            loader.source = "";
            loader.source = root.pageUrl;
            loader.item.ctx = fake.ctx;
            tryVerify(() => loader.item.changedSettings["indent"] === "Spaces");
            loader.item.resetSetting("indent");
            tryVerify(() => fake.calls.some(c => c[1] === "config-reset"));
            compare(fake.calls.find(c => c[1] === "config-reset")[2], ["indent"]);
        }

        function test_reads_and_shows() {
            tryCompare(row("default"), "label", "Text opens in KWrite, Markdown in Marknote.");
            compare(fake.calls[0], ["watch", "config"]);
            tryVerify(() => label("1 note in ~/Documents/Notes. Newest: Groceries.") !== null);
            tryCompare(row("line_numbers"), "value", true);
            tryCompare(row("trim_trailing"), "value", false);
            tryCompare(combo("tab_width"), "currentIndex", 2);
            compare(combo("word_wrap").currentIndex, 0);
        }

        function test_a_switch_sets_the_key() {
            tryCompare(row("trim_trailing"), "value", false);
            row("trim_trailing").chosen(true);
            tryVerify(() => setCall() !== undefined);
            compare(setCall()[2], ["trim_trailing", "true"]);
        }

        function test_a_choice_sets_the_key() {
            tryCompare(combo("indent"), "enabled", true);
            combo("indent").activated(1);
            tryVerify(() => setCall() !== undefined);
            compare(setCall()[2], ["indent", "tabs"]);
        }

        function test_make_default() {
            tryVerify(() => button("Make uQword the default") !== null && button("Make uQword the default").visible);
            button("Make uQword the default").clicked();
            tryVerify(() => fake.calls.some(c => c[1] === "default-set"));
        }

        function test_open_app() {
            tryVerify(() => button("Open uQword") !== null);
            button("Open uQword").clicked();
            tryVerify(() => fake.calls.some(c => c[0] === "openApp" && c[1] === "io.github.asafelobotomy.uqword.desktop"));
        }

        function test_failed_change_shows_why() {
            fake.commands = Object.assign({}, fake.commands, { "config-set": { code: 2, error: "exit 2: uqword: no such setting" } });
            tryCompare(row("auto_pairs"), "value", true);
            row("auto_pairs").chosen(false);
            tryVerify(() => label("no such setting") !== null);
        }

        function test_failed_read_shows_error() {
            fake.commands = Object.assign({}, fake.commands, { config: { error: "timed out" } });
            loader.source = "";
            loader.source = root.pageUrl;
            loader.item.ctx = fake.ctx;
            tryCompare(loader.item, "configError", "timed out");
        }
    }
}
