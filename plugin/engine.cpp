// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include "kwinpointer.h"
#include "scene.h"
#include <QFileInfo>
#include <algorithm>
#include <utility>

namespace {
// Scenes that never stop are drawn less often while nobody plays with them. They keep their speed.
constexpr int restAfter = 3000, restRate = 24;

struct Header {
    qint32 columns, rows, first, count, alive, pace;
};
}

// The build for processors since about 2013 does the same work in a tenth less time.
static QString program(const QString &plain) {
#if defined(__x86_64__) && defined(__GNUC__)
    static const bool modern = __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma") && __builtin_cpu_supports("bmi2");
    const QString fast = plain + QStringLiteral("-v3");
    if (modern && QFileInfo(fast).isExecutable())
        return fast;
#endif
    return plain;
}

QList<Engine *> Engine::s_all;

Engine::Engine(const Settings &settings) : m_settings(settings) {
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &Engine::step);
    m_resize.setSingleShot(true);
    m_resize.setInterval(80);
    connect(&m_resize, &QTimer::timeout, this, &Engine::measure);
    m_again.setSingleShot(true);
    connect(&m_again, &QTimer::timeout, this, &Engine::restart);
    s_all.append(this);
    if (m_settings.everywhere)
        KWinPointer::join(this);
}
Engine::~Engine() {
    s_all.removeOne(this);
    if (m_settings.everywhere)
        KWinPointer::leave(this);
    stop();
}
Engine *Engine::join(Scene *scene, const Settings &settings) {
    Engine *engine = nullptr;
    for (Engine *e : std::as_const(s_all))
        if (e->m_settings == settings)
            engine = e;
    if (!engine)
        engine = new Engine(settings);
    engine->m_scenes.append(scene);
    scene->setFailed(engine->m_failed);
    engine->m_resize.start();
    return engine;
}
void Engine::leave(Scene *scene) {
    m_scenes.removeOne(scene);
    if (m_scenes.isEmpty()) {
        delete this;
        return;
    }
    m_unseen = false; // it may have been the one to draw it
    m_resize.start();
    schedule();
}
bool Engine::covered(const Scene *scene) const { return m_covered.contains(scene->screenName()); }
bool Engine::hidden() const {
    return std::all_of(m_scenes.begin(), m_scenes.end(), [this](const Scene *s) { return covered(s); });
}
void Engine::setCovered(const QStringList &screens) {
    const QStringList before = std::exchange(m_covered, screens);
    // A covered screen gets no pictures, so hand it the latest.
    if (!m_image.isNull())
        for (Scene *scene : std::as_const(m_scenes))
            if (before.contains(scene->screenName()) && !covered(scene))
                scene->show(m_image, m_shownCanvas, m_shownCharacter);
    schedule();
}
void Engine::pointerAt(const QPointF &global) {
    for (const Scene *scene : std::as_const(m_scenes))
        if (scene->place().contains(global))
            return look(global);
    turn({.5, .5}); // on a screen with something else: look ahead
}
void Engine::look(const QPointF &global) {
    if (m_canvas.isEmpty())
        return;
    const QPointF at = global - m_canvas.topLeft();
    turn({qBound(0., at.x() / m_canvas.width(), 1.), qBound(0., at.y() / m_canvas.height(), 1.)});
}
void Engine::turn(const QPointF &point) {
    if (point == m_point)
        return;
    m_point = point;
    m_turned = true;
    m_rest.start();
    schedule();
}
// Characters are whole pixels on the finest screen, so they stay sharp at any scale. On a screen
// with another scale some are a pixel narrower, which keeps the picture in step with its neighbour.
void Engine::measure() {
    QRectF canvas;
    qreal ratio = 0;
    for (const Scene *scene : std::as_const(m_scenes)) {
        const QRectF place = scene->place();
        if (place.isEmpty())
            continue;
        canvas |= place;
        ratio = qMax(ratio, scene->ratio());
    }
    if (canvas.isEmpty())
        return;
    const qreal k = ratio * m_settings.scaling;
    const QSizeF character(qMax(3, qRound(7 * k)) / ratio, qMax(5, qRound(12 * k)) / ratio);
    const QSize size(qRound(canvas.width() * 7 / character.width()), qRound(canvas.height() * 12 / character.height()));
    const bool same = size == m_asked;
    m_canvas = canvas;
    m_character = character;
    m_asked = size;
    if (!same || !m_process) {
        // A size change starts the scene over, so a new process loses nothing and needs no bookkeeping.
        if (!m_again.isActive() && !m_failed)
            restart();
        return;
    }
    if (m_first)
        return;
    m_shownCanvas = canvas;
    m_shownCharacter = character;
    for (Scene *scene : std::as_const(m_scenes))
        scene->show(m_image, canvas, character);
}
void Engine::stop() {
    m_timer.stop();
    m_again.stop();
    if (!m_process)
        return;
    QProcess *old = m_process;
    m_process = nullptr;
    old->disconnect(this);
    old->setParent(nullptr);
    connect(old, &QProcess::finished, old, &QObject::deleteLater);
    connect(old, &QProcess::errorOccurred, old, &QObject::deleteLater);
    old->closeWriteChannel();
    if (old->state() == QProcess::NotRunning)
        old->deleteLater();
    else
        old->kill(); // it has nothing to save
}
void Engine::restart() {
    if (m_asked.isEmpty())
        return;
    stop();
    m_buffer.clear();
    m_moving = m_unseen = false;
    m_first = m_turned = m_waiting = true;
    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::ForwardedErrorChannel);
    connect(m_process, &QProcess::readyReadStandardOutput, this, &Engine::read);
    connect(m_process, &QProcess::finished, this, &Engine::ended);
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            ended();
    });
    m_alive.start();
    m_process->start(program(m_settings.program), {m_settings.name});
    m_process->write(QByteArray("S ") + QByteArray::number(m_asked.width()) + ' ' + QByteArray::number(m_asked.height()) + '\n');
}
void Engine::setFailed(bool failed) {
    m_failed = failed;
    for (Scene *scene : std::as_const(m_scenes))
        scene->setFailed(failed);
}
void Engine::ended() {
    qWarning("asciiwm: the scene \"%s\" ended: %s", qPrintable(m_settings.name), qPrintable(m_process->errorString()));
    if (m_alive.elapsed() > 60000)
        m_crashes = 0;
    stop();
    if (++m_crashes > 3)
        setFailed(true);
    else
        m_again.start(1000 * m_crashes);
}
void Engine::read() {
    m_buffer += m_process->readAllStandardOutput();
    Header head;
    if (m_buffer.size() < qsizetype(sizeof head))
        return;
    memcpy(&head, m_buffer.constData(), sizeof head);
    if (head.columns < 1 || head.rows < 1 || head.columns > 4096 || head.rows > 4096 || head.first < 0 || head.count < 0 ||
        head.count > head.rows - head.first) {
        m_process->kill();
        return;
    }
    const qsizetype line = qsizetype(head.columns) * 4;
    if (m_buffer.size() < qsizetype(sizeof head) + line * head.count)
        return;
    m_waiting = false;
    m_moving = head.alive;
    m_pace = qBound(5000, head.pace, 1000000);
    if (head.count) {
        const QSize size(head.columns, head.rows);
        if (m_image.size() != size) {
            m_image = QImage(size, QImage::Format_ARGB32_Premultiplied);
            m_image.fill(0);
        }
        for (int j = 0; j < head.count; j++)
            memcpy(m_image.scanLine(head.first + j), m_buffer.constData() + sizeof head + line * j, line);
        const bool first = std::exchange(m_first, false);
        if (first) {
            m_shownCanvas = m_canvas;
            m_shownCharacter = m_character;
        }
        m_unseen = true;
        for (Scene *scene : std::as_const(m_scenes))
            if (first || !covered(scene))
                scene->show(m_image, m_shownCanvas, m_shownCharacter);
    }
    m_buffer.clear(); // one question at a time, so nothing follows an answer
    schedule();
}
void Engine::drawn() {
    m_unseen = false;
    schedule();
}
// The next step comes only once a window drew the last picture: what nobody sees costs nothing.
void Engine::schedule() {
    if (!m_process || m_waiting || m_unseen || m_timer.isActive() || !(m_moving || m_turned) || hidden())
        return;
    const bool rests = !m_rest.isValid() || m_rest.elapsed() > restAfter;
    const int gap = qMax(m_pace, 1000000 / (rests ? qMin(restRate, m_settings.rate) : m_settings.rate)) / 1000;
    m_timer.start(m_since.isValid() ? qMax<qint64>(0, gap - m_since.elapsed()) : 0);
}
void Engine::step() {
    if (!m_process || m_waiting || m_unseen || hidden())
        return;
    m_since.start();
    m_turned = false;
    m_waiting = true;
    m_process->write(QByteArray("P ") + QByteArray::number(m_point.x(), 'f', 5) + ' ' + QByteArray::number(m_point.y(), 'f', 5) + '\n');
}
