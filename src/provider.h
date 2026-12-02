// `uqword provider`: uQword's rows in uQ's launcher (look=see>do_). A session D-Bus service,
// io.github.asafelobotomy.uqword.Launcher at /org/uq/Launcher1 (org.uq.Launcher1.Provider), that
// finds notes (by title and text) and recently opened files, offers "New note: <words>", and
// opens the chosen one in uQword. Started by D-Bus when the launcher opens; exits after 60 s idle.
#pragma once

namespace uqword {

int runProvider(int argc, char **argv);

} // namespace uqword
