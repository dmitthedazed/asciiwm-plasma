// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QImage>
#include <QPointer>
#include <QQuickItem>
#include <QTimer>
#include <QUrl>

class Engine;
class Provider;

// An item that shows nothing itself and offers an image to a ShaderEffect.
class ImageSource : public QQuickItem {
    Q_OBJECT
public:
    explicit ImageSource(QQuickItem *parent = nullptr);
    ~ImageSource() override;
    bool isTextureProvider() const override { return true; }
    QSGTextureProvider *textureProvider() const override;

protected:
    QSGNode *updatePaintNode(QSGNode *, UpdatePaintNodeData *) override;
    void releaseResources() override;
    void setImage(const QImage &image);
    virtual void shown() {}
    QImage m_image;

private Q_SLOTS:
    void invalidateSceneGraph();

private:
    mutable Provider *m_provider = nullptr;
    bool m_fresh = false;
};

// The printable ASCII characters in 16 columns and 6 rows, drawn at the exact size they are shown.
class Glyphs : public ImageSource {
    Q_OBJECT
    Q_PROPERTY(QSize cell READ cell WRITE setCell NOTIFY cellChanged)
public:
    QSize cell() const { return m_cell; }
    void setCell(const QSize &cell);
Q_SIGNALS:
    void cellChanged();

private:
    QSize m_cell;
};

// The part of a scene that one screen shows, one pixel per character: the code in alpha and the
// colour in RGB. Scenes with the same settings share an engine and so continue each other.
class Scene : public ImageSource {
    Q_OBJECT
    Q_PROPERTY(QUrl renderer MEMBER m_renderer WRITE setRenderer NOTIFY changed)
    Q_PROPERTY(QString name MEMBER m_name WRITE setName NOTIFY changed)
    Q_PROPERTY(qreal scaling MEMBER m_scaling WRITE setScaling NOTIFY changed)
    Q_PROPERTY(int rate MEMBER m_rate WRITE setRate NOTIFY changed)
    Q_PROPERTY(bool everywhere MEMBER m_everywhere WRITE setEverywhere NOTIFY changed)
    Q_PROPERTY(bool span MEMBER m_span WRITE setSpan NOTIFY changed)
    // What the shader needs, all in pixels of the screen except for the grid.
    Q_PROPERTY(QSize cell READ cell NOTIFY viewChanged)     // a character as it is drawn
    Q_PROPERTY(QSizeF pitch READ pitch NOTIFY viewChanged)  // from one character to the next
    Q_PROPERTY(QPointF origin READ origin NOTIFY viewChanged) // of this part in the whole picture
    Q_PROPERTY(QSizeF pixels READ pixels NOTIFY viewChanged)
    Q_PROPERTY(QSize grid READ grid NOTIFY viewChanged)
    Q_PROPERTY(bool failed READ failed NOTIFY failedChanged)
public:
    explicit Scene(QQuickItem *parent = nullptr);
    ~Scene() override;
    void setRenderer(const QUrl &url) { set(m_renderer, url); }
    void setName(const QString &name) { set(m_name, name); }
    void setScaling(qreal scaling) { set(m_scaling, qBound(.5, scaling, 6.)); }
    void setRate(int rate) { set(m_rate, qBound(5, rate, 60)); }
    void setEverywhere(bool on) { set(m_everywhere, on); }
    void setSpan(bool on) { set(m_span, on); }
    QSize cell() const { return m_cell; }
    QSizeF pitch() const { return m_pitch; }
    QPointF origin() const { return m_origin; }
    QSizeF pixels() const { return m_pixels; }
    QSize grid() const { return m_image.size(); }
    bool failed() const { return m_failed; }

    // For the engine. The place is in global coordinates, and empty while there is nothing to show.
    QRectF place() const;
    qreal ratio() const;
    QString screenName() const;
    void show(const QImage &image, const QRectF &canvas, const QSizeF &character);
    void setFailed(bool failed);

Q_SIGNALS:
    void changed();
    void viewChanged();
    void failedChanged();

protected:
    void componentComplete() override;
    void geometryChange(const QRectF &now, const QRectF &before) override;
    void itemChange(ItemChange change, const ItemChangeData &data) override;
    bool eventFilter(QObject *object, QEvent *event) override;
    void shown() override;

private:
    template <typename T> void set(T &member, const T &value) {
        if (member == value)
            return;
        member = value;
        Q_EMIT changed();
        m_settle.start();
    }
    void join();
    void leave();
    void moved();
    void watchScreen();

    QUrl m_renderer;
    QString m_name;
    qreal m_scaling = 1;
    int m_rate = 45;
    bool m_everywhere = false, m_span = false, m_failed = false;
    QSize m_cell{7, 12};
    QSizeF m_pitch{7, 12}, m_pixels;
    QPointF m_origin;
    QPointer<QQuickWindow> m_watched;
    QMetaObject::Connection m_screen, m_place;
    QPointer<Engine> m_engine;
    QTimer m_settle; // several settings change at once
};
