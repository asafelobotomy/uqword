// uqword's settings: one JSON file (~/.config/uqword/config.json) that the window, the CLI
// (`uqword config ...`) and uQ Settings' page all read and write. Only known keys with valid
// values are ever written; a bad or missing file means the defaults.
#pragma once

#include "uqsettings.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace uqword {

using Key = uqsettings::Key;

/// Every setting, in the order the page and `config show` list them.
const QList<Key> &keys();
const Key *findKey(const QString &name);

/// $UQWORD_CONFIG, else $XDG_CONFIG_HOME/uqword/config.json, else ~/.config/uqword/config.json.
QString configPath();

class Config : public uqsettings::Settings {
public:
    explicit Config(QString path = configPath()) : Settings(keys(), std::move(path)) {}
};

} // namespace uqword
