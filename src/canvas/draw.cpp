#include "document/document.hpp"
#include "canvas/shape_items.hpp"
#include <QGraphicsScene>
#include <QMouseEvent>
#include <algorithm>

namespace {
    constexpr double kRoundedRadius = 8.0;

    // A smaller stroke is not added to the document.
    bool isLongEnough(const QPolygonF &stroke, double min_size) {
        const QRectF area = stroke.boundingRect();
        return area.width() >= min_size || area.height() >= min_size;
    }

    // How far a line can reach from its points. The tip of a sharp corner goes the furthest.
    qreal reach(const QPen &pen) { return pen.widthF() * pen.miterLimit(); }
}

double Canvas::minSize() const { return CanvasInternal::kMinSize / zoom(); }

std::shared_ptr<GraphicsObject> Canvas::createModelFromDrag(const QPointF &end_point) const {
    const double min_size = minSize();
    const QPointF &start = start_point_;
    const qreal length = QLineF(start, end_point).length();
    const QRectF area = QRectF(start, end_point).normalized();
    std::shared_ptr<GraphicsObject> model;
    switch (current_tool_) {
        case Tool::Select:
        case Tool::Text: break;
        case Tool::Freehand:
            if (isLongEnough(freehand_points_, min_size)) model = std::make_shared<Polyline>(PolylineItem::toModelPoints(freehand_points_));
            break;
        case Tool::Line:
            if (length >= min_size) model = std::make_shared<Line>(start.x(), start.y(), end_point.x(), end_point.y());
            break;
        case Tool::Circle:
            if (length >= min_size) model = std::make_shared<Circle>(start.x(), start.y(), length);
            break;
        case Tool::Hexagon:
            if (length >= min_size) model = std::make_shared<Hexagon>(start.x(), start.y(), length);
            break;
        case Tool::Rectangle:
        case Tool::RoundedRectangle:
            if (area.width() >= min_size && area.height() >= min_size) {
                const double radius = current_tool_ == Tool::RoundedRectangle ? kRoundedRadius : 0.0;
                model = std::make_shared<Rectangle>(area.x(), area.y(), area.width(), area.height(), radius);
            }
            break;
    }
    if (!model) return nullptr;
    model->setStroke(shape_prototype_->getStroke());
    model->setStrokeWidth(shape_prototype_->getStrokeWidth());
    model->setFill(model->canFill() ? shape_prototype_->getFill() : "none");
    return model;
}

void Canvas::updatePreview(const QPointF &end_point) {
    const auto model = createModelFromDrag(end_point);
    if (!model) {
        preview_item_.reset();
        return;
    }
    if (!preview_item_) {
        preview_item_ = createItem(model->getKind());
        preview_item_->graphicsItem()->setZValue(CanvasInternal::kTopZ);
        scene_->addItem(preview_item_->graphicsItem());
    }
    preview_item_->setModel(model);
}

void Canvas::addFreehandPoint(const QPointF &pos) {
    const bool was_shown = isLongEnough(freehand_points_, minSize());
    freehand_points_.append(pos);
    // The line also gets a corner at the point before, which can change how that part looks.
    repaintFreehand(was_shown ? std::max<qsizetype>(freehand_points_.size() - 3, 0) : 0);
}

void Canvas::repaintFreehand(qsizetype first) {
    const qreal margin = reach(ShapeItem::makePen(*shape_prototype_));
    const QRectF area = QPolygonF(freehand_points_.sliced(first)).boundingRect().adjusted(-margin, -margin, margin, margin);
    viewport()->update(mapFromScene(area).boundingRect().adjusted(-2, -2, 2, 2));  // Smooth edges
}

void Canvas::drawForeground(QPainter *painter, const QRectF &rect) {
    QGraphicsView::drawForeground(painter, rect);
    if (!isLongEnough(freehand_points_, minSize())) return;
    const QPen pen = ShapeItem::makePen(*shape_prototype_);
    const qreal margin = reach(pen);
    const QRectF visible = rect.adjusted(-margin, -margin, margin, margin);
    // Only the lines near `rect`, because outlining a long stroke is slow. They are one path,
    // so that they look the same as the whole stroke where they cross.
    QPainterPath path;
    qsizetype last = -1;  // Point that the path has reached
    for (qsizetype i = 1; i < freehand_points_.size(); ++i) {
        const QPointF &from = freehand_points_[i - 1];
        const QPointF &to = freehand_points_[i];
        // Not QRectF::intersects(), which is false for a level or upright line.
        if (std::max(from.x(), to.x()) < visible.left() || std::min(from.x(), to.x()) > visible.right() ||
            std::max(from.y(), to.y()) < visible.top() || std::min(from.y(), to.y()) > visible.bottom()) continue;
        if (last != i - 1) path.moveTo(from);
        path.lineTo(to);
        last = i;
    }
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(path);
}

void Canvas::stopDrawing() {
    is_drawing_ = false;
    if (!freehand_points_.isEmpty()) repaintFreehand(0);
    freehand_points_.clear();
    preview_item_.reset();
}

void Canvas::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton || !is_drawing_) {
        QGraphicsView::mouseReleaseEvent(event);
        if (event->button() == Qt::LeftButton) {
            // The scene has moved or resized the items; this makes the change undoable.
            const bool changed = commitEdits("Change Shape");
            if (press_deselects_ && !changed) clearSelection();
            press_deselects_ = false;
        }
        return;
    }
    const QPointF end_point = mapToScene(event->pos());
    if (current_tool_ == Tool::Text) {
        auto *existing = dynamic_cast<TextItem *>(itemAt(event->pos()));
        if (!existing) {
            startText(end_point);
            return;
        }
        finishTool();
        existing->startEditing();
        return;
    }
    if (current_tool_ == Tool::Freehand && freehand_points_.last() != end_point) freehand_points_.append(end_point);
    const ShapePtr shape = createModelFromDrag(end_point);
    stopDrawing();
    if (shape) document_->addShapes("Add Shape", {shape});
}
