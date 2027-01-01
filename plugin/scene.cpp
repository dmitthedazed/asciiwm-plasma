// SPDX-License-Identifier: GPL-3.0-or-later
#include "scene.h"
#include "engine.h"
#include <QMouseEvent>
#include <QPainter>
#include <QQuickWindow>
#include <QRunnable>
#include <QSGTexture>
#include <QSGTextureProvider>
#include <QScreen>
#include <QtMath>
#include <memory>

class Provider : public QSGTextureProvider {
public:
    QSGTexture *texture() const override { return held.get(); }
    std::unique_ptr<QSGTexture> held;
};

ImageSource::ImageSource(QQuickItem *parent) : QQuickItem(parent) { setFlag(ItemHasContents); }
ImageSource::~ImageSource() = default;

QSGTextureProvider *ImageSource::textureProvider() const {
    if (!m_provider)
        m_provider = new Provider;
    return m_provider;
}
QSGNode *ImageSource::updatePaintNode(QSGNode *node, UpdatePaintNodeData *) {
    auto *provider = static_cast<Provider *>(textureProvider());
    if (!m_image.isNull() && (m_fresh || !provider->held)) {
        /* T5: texture is recreated only on fresh frames (m_fresh gate), not on
         * every render pass. True GPU-texture reuse for same-size content updates
         * would require a QSGDynamicTexture subclass (public QSGTexture has no
         * pixel-update API); deferred to avoid risky RHI-specific code here. */
        provider->held.reset(window()->createTextureFromImage(m_image));
        provider->held->setFiltering(QSGTexture::Nearest);
        m_fresh = false;
        Q_EMIT provider->textureChanged();
        shown();
    }
    return node;
}
// Textures belong to the render thread.
void ImageSource::releaseResources() {
    if (!m_provider)
        return;
    struct Drop : QRunnable {
        explicit Drop(Provider *p) : provider(p) {}
        void run() override { delete provider; }
        Provider *provider;
    };
    window()->scheduleRenderJob(new Drop(m_provider), QQuickWindow::BeforeSynchronizingStage);
    m_provider = nullptr;
}
void ImageSource::invalidateSceneGraph() {
    delete m_provider;
    m_provider = nullptr;
}
void ImageSource::setImage(const QImage &image) {
    m_image = image;
    m_fresh = true;
    update();
}

void Glyphs::setCell(const QSize &cell) {
    if (cell == m_cell || cell.isEmpty())
        return;
    m_cell = cell;
    QImage sheet(cell.width() * 16, cell.height() * 6, QImage::Format_ARGB32_Premultiplied);
    sheet.fill(Qt::black);
    QFont font(QStringLiteral("DejaVu Sans Mono"));
    font.setStyleHint(QFont::Monospace);
    font.setBold(true);
    font.setPixelSize(qMax(1, qRound(cell.height() * 11 / 12.)));
    QPainter paint(&sheet);
    paint.setFont(font);
    paint.setPen(Qt::white);
    for (int k = 0; k < 95; k++) {
        const QRect box(QPoint(k % 16 * cell.width(), k / 16 * cell.height()), cell);
        paint.setClipRect(box);
        paint.drawText(QPointF(box.x(), box.y() + qRound(cell.height() * 10 / 12.)), QString(QChar(32 + k)));
    }
    paint.end();
    setImage(sheet);
    Q_EMIT cellChanged();
}

Scene::Scene(QQuickItem *parent) : ImageSource(parent) {
    m_settle.setSingleShot(true);
    m_settle.setInterval(0);
    connect(&m_settle, &QTimer::timeout, this, &Scene::join);
}
Scene::~Scene() { leave(); }
void Scene::leave() {
    if (m_engine)
        m_engine->leave(this);
    m_engine = nullptr;
}
void Scene::join() {
    if (!isComponentComplete())
        return;
    leave();
    if (!m_name.isEmpty() && m_renderer.isLocalFile())
        m_engine = Engine::join(this, {m_renderer.toLocalFile(), m_name, m_scaling, m_rate, m_everywhere, m_span ? nullptr : this});
}
void Scene::componentComplete() {
    QQuickItem::componentComplete();
    m_settle.start();
}
void Scene::moved() {
    if (m_engine)
        m_engine->moved();
}
void Scene::geometryChange(const QRectF &now, const QRectF &before) {
    QQuickItem::geometryChange(now, before);
    moved();
}
void Scene::itemChange(ItemChange change, const ItemChangeData &data) {
    if (change == ItemSceneChange) {
        if (m_watched) {
            m_watched->removeEventFilter(this);
            disconnect(m_screen);
        }
        m_watched = data.window;
        // The desktop lies above the wallpaper and keeps hover to itself, so watch the window.
        if (m_watched) {
            m_watched->installEventFilter(this);
            m_screen = connect(m_watched, &QWindow::screenChanged, this, &Scene::watchScreen);
        }
        watchScreen();
    }
    if (change == ItemDevicePixelRatioHasChanged)
        moved();
    QQuickItem::itemChange(change, data);
}
void Scene::watchScreen() {
    disconnect(m_place);
    if (m_watched && m_watched->screen())
        m_place = connect(m_watched->screen(), &QScreen::geometryChanged, this, &Scene::moved);
    moved();
}
bool Scene::eventFilter(QObject *object, QEvent *event) {
    if (object == m_watched && event->type() == QEvent::MouseMove && m_engine)
        m_engine->look(place().topLeft() + mapFromScene(static_cast<QMouseEvent *>(event)->position()));
    return QQuickItem::eventFilter(object, event);
}
// A Wayland window does not know where it is; the desktop fills its screen.
QRectF Scene::place() const {
    if (!window() || !window()->screen() || width() < 16 || height() < 16)
        return {};
    return {window()->screen()->geometry().topLeft() + mapToScene({0, 0}), size()};
}
qreal Scene::ratio() const { return window() ? window()->effectiveDevicePixelRatio() : 1; }
QString Scene::screenName() const { return window() && window()->screen() ? window()->screen()->name() : QString(); }
void Scene::show(const QImage &image, const QRectF &canvas, const QSizeF &character) {
    const QRectF at = place();
    if (at.isEmpty())
        return;
    const qreal k = ratio();
    const QSizeF pitch = character * k, pixels = at.size() * k;
    const QSize cell(qCeil(pitch.width() - .001), qCeil(pitch.height() - .001));
    const QPointF origin(qRound((at.x() - canvas.x()) * k), qRound((at.y() - canvas.y()) * k));
    const bool other = image.size() != m_image.size() || pitch != m_pitch || pixels != m_pixels || origin != m_origin || cell != m_cell;
    m_pitch = pitch;
    m_pixels = pixels;
    m_cell = cell;
    m_origin = origin;
    setImage(image);
    if (other)
        Q_EMIT viewChanged();
}
void Scene::setFailed(bool failed) {
    if (failed == m_failed)
        return;
    m_failed = failed;
    Q_EMIT failedChanged();
}
// Runs on the render thread while this one waits.
void Scene::shown() {
    QMetaObject::invokeMethod(this, [this] {
        if (m_engine)
            m_engine->drawn();
    }, Qt::QueuedConnection);
}
