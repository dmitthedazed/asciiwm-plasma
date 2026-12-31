// SPDX-License-Identifier: GPL-3.0-or-later
#include "kwinpointer.h"
#include "engine.h"
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QTemporaryFile>
#include <QTimer>

static const QString kwin = QStringLiteral("org.kde.KWin");
static const QString path = QStringLiteral("/AsciiWmPlasma");

static QDBusMessage scripting(const char *method, const QVariantList &arguments) {
    QDBusMessage m = QDBusMessage::createMethodCall(kwin, QStringLiteral("/Scripting"), QStringLiteral("org.kde.kwin.Scripting"),
                                                    QLatin1String(method));
    m.setArguments(arguments);
    return m;
}

KWinPointer::KWinPointer() : QObject(QCoreApplication::instance()) {
    // Not the process id: after a crash the next Plasma has to find and replace what the last one left in KWin.
    m_script = QStringLiteral("asciiwm-plasma-pointer-") + QCoreApplication::applicationName();
    QDBusConnection::sessionBus().registerObject(path, this, QDBusConnection::ExportScriptableSlots);
    // "Show desktop" uncovers the wallpaper without changing the windows, and scripts are not told.
    QDBusConnection::sessionBus().connect(kwin, QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"),
                                          QStringLiteral("showingDesktopChanged"), this, SLOT(showingDesktop(bool)));
    auto *watcher = new QDBusServiceWatcher(kwin, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForRegistration, this);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, [this] {
        if (!m_engines.isEmpty())
            load();
    });
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, &KWinPointer::unload);
}
KWinPointer *KWinPointer::self() {
    static QPointer<KWinPointer> one = new KWinPointer;
    return one;
}
void KWinPointer::join(Engine *engine) {
    KWinPointer *p = self();
    if (!p)
        return;
    const bool first = p->m_engines.isEmpty();
    p->m_engines.insert(engine);
    if (first)
        p->load();
    else
        engine->setCovered(p->m_showing ? QStringList() : p->m_covered);
}
void KWinPointer::leave(Engine *engine) {
    if (!QCoreApplication::instance())
        return;
    KWinPointer *p = self();
    if (p && p->m_engines.remove(engine) && p->m_engines.isEmpty())
        p->unload();
}
void KWinPointer::unload() {
    m_covered.clear();
    QDBusConnection::sessionBus().call(scripting("unloadScript", {m_script}), QDBus::NoBlock);
}
void KWinPointer::load(int tries) {
    if (m_engines.isEmpty())
        return;
    QFile source(QStringLiteral(":/asciiwm-plasma/pointer.js"));
    auto *file = new QTemporaryFile(this);
    if (!source.open(QIODevice::ReadOnly) || !file->open()) {
        delete file;
        return;
    }
    QByteArray text = source.readAll();
    text.replace("@SERVICE@", QDBusConnection::sessionBus().baseService().toLatin1());
    text.replace("@PATH@", path.toLatin1());
    file->write(text);
    file->flush();
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.asyncCall(scripting("unloadScript", {m_script}));
    auto *call = new QDBusPendingCallWatcher(bus.asyncCall(scripting("loadScript", {file->fileName(), m_script})), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this, call, file, tries] {
        const QDBusPendingReply<int> id = *call;
        call->deleteLater();
        if (id.isError() || id.value() < 0) {
            file->deleteLater();
            // KWin takes a moment to let go of an unloaded script and refuses its name until then.
            if (tries > 1) {
                QTimer::singleShot(300, this, [this, tries] { load(tries - 1); });
                return;
            }
            qWarning("asciiwm: KWin did not load the pointer script; only the bare desktop is watched");
            return;
        }
        auto *run = new QDBusPendingCallWatcher(
            QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(
                kwin, QStringLiteral("/Scripting/Script%1").arg(id.value()), QStringLiteral("org.kde.kwin.Script"), QStringLiteral("run"))),
            this);
        connect(run, &QDBusPendingCallWatcher::finished, this, [run, file] { // KWin has read it by now
            run->deleteLater();
            file->deleteLater();
        });
    });
}
void KWinPointer::moved(const QString &place) {
    const QStringList at = place.split(QLatin1Char(' '));
    if (at.size() != 2)
        return;
    const QPointF point(at[0].toDouble(), at[1].toDouble());
    for (Engine *engine : std::as_const(m_engines))
        engine->pointerAt(point);
}
void KWinPointer::covered(const QString &screens) {
    m_covered = screens.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    tellCovered();
}
void KWinPointer::showingDesktop(bool on) {
    m_showing = on;
    tellCovered();
}
void KWinPointer::tellCovered() {
    for (Engine *engine : std::as_const(m_engines))
        engine->setCovered(m_showing ? QStringList() : m_covered);
}
