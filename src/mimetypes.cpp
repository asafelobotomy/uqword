#include "mimetypes.h"

namespace uqword {

const QStringList &mimeTypes()
{
    static const QStringList all = {
        "text/plain", "text/markdown", "text/x-markdown", "text/x-log", "text/x-readme",
        "application/json", "application/xml", "text/xml", "application/x-yaml",
        "application/yaml", "text/x-yaml", "application/toml", "text/x-toml", "text/x-ini",
        "text/css", "text/x-csrc", "text/x-chdr", "text/x-c++src", "text/x-c++hdr",
        "text/x-python", "text/x-python3", "application/x-shellscript", "text/x-shellscript",
        "text/x-rust", "text/x-go", "text/x-java", "application/javascript", "text/javascript",
        "application/x-typescript", "text/x-qml", "text/x-cmake", "text/x-makefile",
        "text/x-patch", "text/x-diff", "text/x-lua", "text/x-sql", "application/sql",
        "text/x-csharp", "text/x-php", "application/x-php", "text/x-ruby", "application/x-ruby",
        "text/x-kotlin", "text/x-tex", "text/x-bibtex", "text/x-nix", "text/x-systemd-unit",
    };
    return all;
}

} // namespace uqword
