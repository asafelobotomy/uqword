cmake_minimum_required(VERSION 3.21)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" UQWORD_VERSION LIMIT_COUNT 1)
project(uqword VERSION ${UQWORD_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(UQWORD_TESTS "Build the core tests" ON)

# Qt 6.7+: QQuickTextDocument's `modified`. KSyntaxHighlighting (KDE's syntax-highlighting,
# Qt only, no Kirigami) colours 300+ languages, as in Kate and KWrite.
find_package(Qt6 6.7 REQUIRED COMPONENTS Core Gui Quick QuickControls2 Network DBus)
# QZipReader (reading .odt) is Qt-private: the package is rebuilt with each Qt release anyway.
set(QT_NO_PRIVATE_MODULE_WARNING ON)
find_package(Qt6 REQUIRED COMPONENTS CorePrivate)
find_package(KF6SyntaxHighlighting REQUIRED)

qt_standard_project_setup(REQUIRES 6.7)

# Everything that needs no window: settings, files, find/replace, notes, the session, the
# default app, the code colours. The CLI subcommands and the tests use only this.
add_library(uqword_core STATIC
    src/config.cpp src/uqsettings.cpp src/uqsettings.h src/uqmimeapps.cpp src/uqmimeapps.h src/config.h
    src/fileio.cpp src/fileio.h
    src/textops.cpp src/textops.h
    src/notes.cpp src/notes.h
    src/foldersearch.cpp src/foldersearch.h
    src/session.cpp src/session.h
    src/mimetypes.cpp src/mimetypes.h
    src/defaultapp.cpp src/defaultapp.h
    src/syntaxtheme.cpp src/syntaxtheme.h
    src/theme.h src/uqtheme.cpp src/uqtheme.h
    src/cli.cpp src/cli.h
    src/uqdiag.cpp src/uqdiag.h
    src/odt.cpp src/odt.h
)
target_include_directories(uqword_core PUBLIC src)
target_compile_definitions(uqword_core PUBLIC UQWORD_VERSION="${PROJECT_VERSION}")
# CorePrivate: QZipReader, to read .odt files.
target_link_libraries(uqword_core PUBLIC Qt6::Core Qt6::Gui PRIVATE Qt6::CorePrivate)

qt_add_executable(uqword
    src/main.cpp
    src/uqwheel_quick.cpp src/uqwheel.h
    src/app.cpp src/app.h
    src/editorhelper.cpp src/editorhelper.h
    src/linenumbers.cpp src/linenumbers.h
    src/whitespacemarks.cpp src/whitespacemarks.h
    src/richhelper.cpp src/richhelper.h
    src/spell.cpp src/spellmarks.cpp src/spell.h
    src/morecursors.cpp src/morecursors.h
    src/folderfind.cpp src/folderfind.h
    src/notelinks.cpp src/notelinks.h
    src/portalprint.cpp src/portalprint.h
    src/printjob.cpp src/printjob.h
    src/instance.cpp src/instance.h
    src/provider.cpp src/provider.h
)

# Must be set before the module is defined, or qmldir lists Theme as a plain type.
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(uqword
    URI Uqword
    VERSION 1.0
    QML_FILES
        qml/ConfirmClose.qml
        qml/DocActions.qml
        qml/SpellLayer.qml
        qml/MoreKeys.qml
        qml/FolderPanel.qml
        qml/EditorKeys.qml
        qml/EditorView.qml
        qml/FindBar.qml
        qml/FormatBar.qml
        qml/GoToLine.qml
        qml/IconButton.qml
        qml/KeysHelp.qml
        qml/LanguagePicker.qml
        qml/Lazy.qml
        qml/Main.qml
        qml/MainMenu.qml
        qml/MarkdownPreview.qml
        qml/NotesPanel.qml
        qml/PillButton.qml
        qml/SettingsDialog.qml
        qml/Shortcuts.qml
        qml/StartView.qml
        qml/StatusBar.qml
        qml/Theme.qml
        qml/DiskBar.qml
        qml/DiskWatch.qml
        qml/SessionKeeper.qml
        qml/AdminBar.qml
        qml/ModalKeys.qml
        qml/NanoBar.qml
        qml/vim.js
        qml/vimops.js
        qml/vimmotion.js
        qml/nano.js
        qml/RichBar.qml
        qml/Toast.qml
        qml/ThemedSwitch.qml
        qml/TopBar.qml
        qml/UqCombo.qml
        qml/UqChangedMark.qml
        qml/UqMenuItem.qml
        qml/UqScrollBar.qml
        qml/UqScrollView.qml
        qml/UqPick.qml
        qml/UqCopy.qml
        qml/UqTapArea.qml
        qml/UqFocusRing.qml
        qml/UqErrorLine.qml
        qml/UqThemeBase.qml
        qml/lines.js
        qml/logic.js
        qml/markdown.js
    RESOURCES
        icons/bold.svg icons/case.svg icons/checklist.svg icons/chevron-down.svg icons/chevron-up.svg icons/close.svg icons/code.svg icons/export.svg icons/file.svg icons/heading.svg icons/italic.svg icons/link.svg icons/list-ordered.svg icons/list.svg icons/menu.svg icons/new.svg icons/notes.svg icons/open.svg icons/plus.svg icons/preview.svg icons/quote.svg icons/redo.svg icons/regex.svg icons/replace.svg icons/save.svg icons/search.svg icons/settings.svg icons/strike.svg icons/table.svg icons/undo.svg icons/uqword.svg icons/word.svg icons/wrap.svg icons/underline.svg icons/align-left.svg icons/align-center.svg icons/align-right.svg icons/align-justify.svg icons/indent.svg icons/outdent.svg icons/text-color.svg icons/highlight.svg icons/clear-format.svg icons/rich.svg 
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(HUNSPELL REQUIRED IMPORTED_TARGET hunspell)
target_link_libraries(uqword PRIVATE uqword_core Qt6::Gui Qt6::Quick Qt6::QuickControls2
    Qt6::Network Qt6::DBus KF6::SyntaxHighlighting PkgConfig::HUNSPELL)

include(GNUInstallDirs)
install(TARGETS uqword RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/desktop/io.github.asafelobotomy.uqword.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES packaging/desktop/io.github.asafelobotomy.uqword.metainfo.xml
    DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
install(FILES icons/uqword.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    RENAME io.github.asafelobotomy.uqword.svg)
# uQ's integration files: inert without uQ.
install(DIRECTORY uq/pages/uqword DESTINATION ${CMAKE_INSTALL_DATADIR}/uq/settings/pages)
install(FILES uq/diag/uqword.toml DESTINATION ${CMAKE_INSTALL_DATADIR}/uq/diag)
install(FILES uq/launcher/uqword.provider DESTINATION ${CMAKE_INSTALL_DATADIR}/uq/launcher)
install(FILES uq/launcher/actions/uqword-new-note.appaction DESTINATION ${CMAKE_INSTALL_DATADIR}/uq/launcher/actions)
install(FILES uq/dbus/io.github.asafelobotomy.uqword.Launcher.service DESTINATION ${CMAKE_INSTALL_DATADIR}/dbus-1/services)

if(UQWORD_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(tst_core tests/core/tst_core.cpp)
    target_link_libraries(tst_core PRIVATE uqword_core Qt6::Test)
    add_test(NAME core COMMAND tst_core)
    add_executable(tst_files tests/core/tst_files.cpp)
    target_link_libraries(tst_files PRIVATE uqword_core Qt6::Test)
    add_test(NAME files COMMAND tst_files)
    add_executable(tst_odt tests/core/tst_odt.cpp)
    target_link_libraries(tst_odt PRIVATE uqword_core Qt6::Test Qt6::CorePrivate)
    add_test(NAME odt COMMAND tst_odt)
    set_tests_properties(odt PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
    add_executable(tst_finding tests/core/tst_finding.cpp)
    target_link_libraries(tst_finding PRIVATE uqword_core Qt6::Test)
    add_test(NAME finding COMMAND tst_finding)
    add_executable(tst_spell tests/core/tst_spell.cpp src/spell.cpp src/spellmarks.cpp src/spell.h)
    target_link_libraries(tst_spell PRIVATE uqword_core Qt6::Quick Qt6::Test PkgConfig::HUNSPELL)
    add_test(NAME spell COMMAND tst_spell)
    set_tests_properties(spell PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
endif()
