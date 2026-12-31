// SPDX-License-Identifier: GPL-3.0-or-later
#include "scene.h"
#include <QQmlExtensionPlugin>

class AsciiWmPlasmaPlugin : public QQmlExtensionPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)
public:
    void registerTypes(const char *uri) override {
        qmlRegisterType<Scene>(uri, 1, 0, "Scene");
        qmlRegisterType<Glyphs>(uri, 1, 0, "Glyphs");
    }
};
#include "plugin.moc"
