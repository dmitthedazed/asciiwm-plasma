// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QObject>
#include <QPointer>
#include <QPointF>
#include <QSet>
#include <QStringList>

class Engine;

// Wayland tells a window about the pointer only while it is over that window. This asks KWin for the
// rest with a small script, which is loaded while a wallpaper wants it and never written to a config.
class KWinPointer : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.dmitthedazed.asciiwm.Pointer")
public:
    static void join(Engine *engine);
    static void leave(Engine *engine);

public Q_SLOTS:
    Q_SCRIPTABLE void moved(const QString &place);
    Q_SCRIPTABLE void covered(const QString &screens);

private Q_SLOTS:
    void showingDesktop(bool on);

private:
    KWinPointer();
    static KWinPointer *self();
    void load(int tries = 6);
    void unload();
    QSet<Engine *> m_engines;
    void tellCovered();
    QStringList m_covered;
    bool m_showing = false;
    QString m_script;
};
