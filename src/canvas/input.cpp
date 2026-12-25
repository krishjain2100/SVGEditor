#include "document/document.hpp"
#include "canvas/shape_items.hpp"
#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <algorithm>

namespace {
    constexpr qreal kFreehandPointSpacing = 2.0;  // In screen pixels when zoomed in, for fine details
}

void Canvas::mousePressEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton) { QGraphicsView::mousePressEvent(event); return; }
    if (current_tool_ == Tool::Select) {
        // Clicking a shape that is already selected deselects it.
        auto *hit = itemAt(event->pos());
        press_deselects_ = hit && hit->isSelected() && !hit->hasFocus() && event->modifiers() == Qt::NoModifier;
        QGraphicsView::mousePressEvent(event);
        return;
    }
    finishEditing();
    mouse_pos_ = event->pos();
    start_point_ = mapToScene(mouse_pos_);
    is_drawing_ = true;
    if (current_tool_ == Tool::Freehand) freehand_points_ = {start_point_};
}

void Canvas::mouseDoubleClickEvent(QMouseEvent *event) {
    // The second press of a double click arrives here instead of mousePressEvent.
    if (event->button() == Qt::LeftButton && current_tool_ != Tool::Select) {
        mousePressEvent(event);
        return;
    }
    QGraphicsView::mouseDoubleClickEvent(event);
}

void Canvas::mouseMoveEvent(QMouseEvent *event) {
    if (!is_drawing_ || current_tool_ == Tool::Text) {
        QGraphicsView::mouseMoveEvent(event);
        if (current_tool_ == Tool::Select && event->buttons() == Qt::NoButton) updateCursor(event->pos());
        return;
    }
    mouse_pos_ = event->pos();
    const QPointF scene_pos = mapToScene(mouse_pos_);
    if (current_tool_ != Tool::Freehand) {
        updatePreview(scene_pos);
    } else if (QLineF(freehand_points_.last(), scene_pos).length() >= kFreehandPointSpacing / std::max(1.0, zoom())) {
        addFreehandPoint(scene_pos);
    }
}

void Canvas::keyPressEvent(QKeyEvent *event) {
    if (editedTextItem()) {
        QGraphicsView::keyPressEvent(event);
        return;
    }
    if (event->key() == Qt::Key_Escape) {
        stopDrawing();
        clearSelection();
        emit escapePressed();
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace) {
        emit deleteRequested();
        event->accept();
        return;
    }
    QGraphicsView::keyPressEvent(event);
}

void Canvas::contextMenuEvent(QContextMenuEvent *event) {
    if (editedTextItem()) {  // Has a menu of its own
        QGraphicsView::contextMenuEvent(event);
        return;
    }
    auto *item = itemAt(event->pos());
    if (!item || !item->isSelected()) clearSelection();
    if (item) item->setSelected(true);
    emit menuRequested(event->globalPos());
    event->accept();
}
