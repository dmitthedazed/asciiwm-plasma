// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QElapsedTimer>
#include <QImage>
#include <QObject>
#include <QPointF>
#include <QProcess>
#include <QRectF>
#include <QStringList>
#include <QTimer>

class Scene;

// Runs a scene for one screen or for several, which then are windows onto one large picture.
// It is a process of its own, so that a scene that crashes does not take Plasma with it.
class Engine : public QObject {
    Q_OBJECT
public:
    struct Settings {
        QString program, name;
        qreal scaling;
        int rate;
        bool everywhere;
        const Scene *only; // null if other screens may join
        bool operator==(const Settings &) const = default;
    };
    static Engine *join(Scene *scene, const Settings &settings);
    void leave(Scene *scene);
    void moved() { m_resize.start(); } // a screen or its size
    void drawn();
    void look(const QPointF &global);
    // The pointer in global coordinates and the screens that something hides, from KWin.
    void pointerAt(const QPointF &global);
    void setCovered(const QStringList &screens);

private:
    explicit Engine(const Settings &settings);
    ~Engine() override;
    bool covered(const Scene *scene) const;
    bool hidden() const;
    void turn(const QPointF &point);
    void measure();
    void restart();
    void stop();
    void schedule();
    void step();
    void read();
    void ended();
    void setFailed(bool failed);

    static QList<Engine *> s_all;
    const Settings m_settings;
    QList<Scene *> m_scenes;
    QStringList m_covered;
    QRectF m_canvas, m_shownCanvas; // asked for, and the one of m_image
    QSizeF m_character, m_shownCharacter;
    QSize m_asked;
    QImage m_image;
    QProcess *m_process = nullptr;
    QByteArray m_buffer;
    QTimer m_timer, m_resize, m_again;
    QElapsedTimer m_since, m_alive, m_rest; // since the pointer moved
    QPointF m_point{.6, .4};
    int m_pace = 22000, m_crashes = 0;
    bool m_first = true;    // no picture of this process yet
    bool m_waiting = false; // for an answer of the renderer
    bool m_unseen = false;  // a frame that no window has drawn yet
    bool m_moving = false, m_turned = false, m_failed = false;
};
