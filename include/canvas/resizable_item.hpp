#pragma once

#include "canvas/handle_item.hpp"
#include <QTransform>
#include <algorithm>

// Behaviour shared by every shape that fills a box and has a handle on each corner.
// A subclass only describes its geometry: localRect(), resizeTo(),
// showGeometry(), storeGeometry() and optionally aspect().
template <class Base, class Model>
class Canvas::ResizableItem : public HandleItem<Base, Model> {
protected:
    void showStyle() override {
        this->setPen(ShapeItem::makePen(*this->model_));
        this->setBrush(ShapeItem::makeBrush(*this->model_));
    }

    // Outline of the shape in item coordinates, without the pen.
    virtual QRectF localRect() const = 0;
    // Makes the Qt item fill `scene_rect`, before it is turned.
    virtual void resizeTo(const QRectF &scene_rect) = 0;
    // Fixed height / width ratio, or 0 if the shape can be stretched freely.
    virtual qreal aspect() const { return 0.0; }

    QPolygonF handles() const override {
        const QRectF rect = localRect();
        return QPolygonF({rect.bottomRight(), rect.bottomLeft(), rect.topLeft(), rect.topRight()});
    }
    Qt::CursorShape handleCursor(int handle) const override {
        // Along the diagonal that the handle is on, which turns with the shape.
        static constexpr Qt::CursorShape kCursors[] = {Qt::SizeHorCursor, Qt::SizeFDiagCursor, Qt::SizeVerCursor, Qt::SizeBDiagCursor};
        const int eighths = qRound(this->rotation() / 45.0) + (handle % 2 == 0 ? 1 : 3);
        return kCursors[((eighths % 4) + 4) % 4];
    }
    bool canTurn() const override { return this->model_->canRotate(); }
    QRectF turningBox() const override { return localRect(); }
    QPointF anchorPoint() const override { return localRect().center(); }
    // The corner opposite the dragged one stays where it is.
    void moveHandle(int handle, const QPointF &scene_pos, const QPolygonF &before) override {
        const bool left = handle == 1 || handle == 2;
        const bool top = handle == 2 || handle == 3;
        const QPointF fixed = before[(handle + 2) % 4];
        // Along the sides of the shape, as if it were not turned.
        const QPointF diagonal = QTransform().rotate(-this->rotation()).map(scene_pos - fixed);
        const qreal old_width = QLineF(before[0], before[1]).length();
        const qreal old_height = QLineF(before[0], before[3]).length();
        const qreal min_size = CanvasInternal::kMinSize * this->pixel();
        const auto limit = [min_size](qreal length, qreal old_length) {
            if (old_length <= 0.0) return old_length;  // A flat stroke has nothing to scale
            return std::max(length, std::min(old_length, min_size));
        };
        qreal width = limit(left ? -diagonal.x() : diagonal.x(), old_width);
        qreal height = limit(top ? -diagonal.y() : diagonal.y(), old_height);
        if (aspect() > 0.0) {
            width = std::max(width, height / aspect());
            height = width * aspect();
        }
        const QPointF to_center(left ? -width / 2.0 : width / 2.0, top ? -height / 2.0 : height / 2.0);
        const QPointF center = fixed + QTransform().rotate(this->rotation()).map(to_center);
        resizeTo(QRectF(center.x() - width / 2.0, center.y() - height / 2.0, width, height));
        this->setTransformOriginPoint(anchorPoint());
    }
};
