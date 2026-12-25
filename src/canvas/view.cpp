#include "document/document.hpp"
#include "canvas/shape_items.hpp"
#include <QNativeGestureEvent>
#include <QScrollBar>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

namespace {
    constexpr double kMinZoom = 0.02;
    constexpr double kMaxZoom = 32.0;
    constexpr double kFitMargin = 20.0;  // In pixels
}

void Canvas::setZoom(double zoom) {
    if (is_drawing_) {  // Otherwise the shape would jump away from the mouse
        zoomAt(mouse_pos_, zoom);
        return;
    }
    applyZoom(zoom);
}

void Canvas::applyZoom(double zoom) {
    const double limited = std::clamp(zoom, kMinZoom, kMaxZoom);
    setTransform(QTransform::fromScale(limited, limited));
    emit zoomChanged();
}

void Canvas::fitDrawing(double max_zoom) {
    const QSizeF room = QSizeF(maximumViewportSize()) - QSizeF(2.0 * kFitMargin, 2.0 * kFitMargin);
    const QRectF picture = document_->pictureRect(drawingBounds());
    setZoom(std::min({room.width() / picture.width(), room.height() / picture.height(), max_zoom}));
    centerOn(picture.center());
}

QRectF Canvas::drawingBounds() const {
    QRectF bounds;
    for (const auto &item : items_) bounds = bounds.united(item->bounds());
    return bounds;
}

// Not left to QGraphicsView::AnchorUnderMouse, because Qt does not see the mouse moves of a drawing.
void Canvas::zoomAt(const QPoint &pos, double zoom) {
    // The view scrolls by whole pixels. Keeping the exact point during a pinch, which is many
    // small zooms, stops the rounding from adding up.
    if (mapFromScene(zoom_point_) != pos) zoom_point_ = mapToScene(pos);
    applyZoom(zoom);
    const QPoint shift = mapFromScene(zoom_point_) - pos;
    horizontalScrollBar()->setValue(horizontalScrollBar()->value() + shift.x());
    verticalScrollBar()->setValue(verticalScrollBar()->value() + shift.y());
}

void Canvas::wheelEvent(QWheelEvent *event) {
    if (!(event->modifiers() & Qt::ControlModifier)) {
        QGraphicsView::wheelEvent(event);
        return;
    }
    // One notch of a mouse wheel is 120 units.
    zoomAt(event->position().toPoint(), zoom() * std::pow(kZoomStep, event->angleDelta().y() / 120.0));
    event->accept();
}

bool Canvas::viewportEvent(QEvent *event) {
    if (event->type() == QEvent::NativeGesture) {
        const auto *gesture = static_cast<QNativeGestureEvent *>(event);
        if (gesture->gestureType() == Qt::ZoomNativeGesture) {  // Pinching on a trackpad
            zoomAt(gesture->position().toPoint(), zoom() * (1.0 + gesture->value()));
            return true;
        }
    }
    return QGraphicsView::viewportEvent(event);
}

void Canvas::updateCursor(const QPoint &pos) {
    const auto *item = dynamic_cast<ShapeItem *>(itemAt(pos));
    viewport()->setCursor(item ? item->cursorAt(mapToScene(pos)) : Qt::ArrowCursor);
}
