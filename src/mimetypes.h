// The file types uQword opens: what `uqword default set` claims in mimeapps.list and what the
// desktop file lists. Plain text, Markdown, logs, config formats and source code; never HTML,
// PDFs or office documents (a browser or office suite opens those).
#pragma once

#include <QStringList>

namespace uqword {

const QStringList &mimeTypes();

} // namespace uqword
