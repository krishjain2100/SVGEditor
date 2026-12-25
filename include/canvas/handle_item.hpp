#pragma once

#include "canvas/model_item.hpp"
#include <QLineF>
#include <cmath>

// An item that shows handles while it is selected: some to resize it, and a round one above
// it to turn it. `Base` is the Qt item that draws it.
template <class Base, class Model>
class Canvas::HandleItem : public ModelItem<Base, Model> {
public:
    QRectF bounds() const override {
        if (this->rotation() == 0.0) return this->mapRectToScene(this->outline().boundingRect());
        return this->mapToScene(this->outline()).boundingRect();  // Tighter than a turned rectangle
    }
    QRectF boundingRect() const override { return ShapeItem::boundsWithHandles(Base::boundingRect(), allHandles(), pixel()); }
    QPainterPath shape() const override {
        QPainterPath path = this->outline();
        if (this->isSelected()) ShapeItem::addHandlesToPath(path, allHandles(), pixel());
        return path;
    }
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override {
        const QStyleOptionGraphicsItem plain = ShapeItem::withoutSelection(*option);
        paintShape(painter, &plain, widget);
        if (!this->isSelected()) return;
        if (handles().size() > 2) ShapeItem::drawOutline(painter, handles());  // Would hide a thin line
        paintRotateHandle(painter);
        ShapeItem::drawHandles(painter, handles(), pixel());
    }
    Qt::CursorShape cursorAt(const QPointF &scene_pos) const override {
        const int handle = this->isSelected() ? ShapeItem::findHandle(allHandles(), this->mapFromScene(scene_pos), pixel()) : -1;
        if (handle < 0) return ShapeItem::cursorAt(scene_pos);
        return handle < handles().size() ? handleCursor(handle) : Qt::OpenHandCursor;
    }

protected:
    // Positions of the handles for resizing in item coordinates, in order around the shape.
    virtual QPolygonF handles() const = 0;
    // Resizes the shape to put a handle at `scene_pos`. `before` has the scene positions of
    // all these handles when the drag began.
    virtual void moveHandle(int handle, const QPointF &scene_pos, const QPolygonF &before) = 0;
    virtual Qt::CursorShape handleCursor(int) const { return Qt::PointingHandCursor; }
    // Whether the user can turn the shape, and the box in item coordinates that it turns with.
    virtual bool canTurn() const { return false; }
    virtual QRectF turningBox() const { return {}; }
    virtual void paintShape(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) {
        Base::paint(painter, option, widget);
    }
    void paintRotateHandle(QPainter *painter) const {
        if (!hasRotateHandle()) return;
        const QRectF box = turningBox();
        ShapeItem::drawRotateHandle(painter, QPointF(box.center().x(), box.top()), rotateHandle(), pixel());
    }

    QVariant itemChange(QGraphicsItem::GraphicsItemChange change, const QVariant &value) override {
        // The handle for turning is part of the bounds only while the item is selected.
        if (change == QGraphicsItem::ItemSelectedChange) this->prepareGeometryChange();
        return ModelItem<Base, Model>::itemChange(change, value);
    }
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override {
        const bool can_grab = this->isSelected() && event->button() == Qt::LeftButton;
        dragged_handle_ = can_grab ? ShapeItem::findHandle(allHandles(), event->pos(), pixel()) : -1;
        if (dragged_handle_ < 0) {
            Base::mousePressEvent(event);
            return;
        }
        grab_offset_ = event->scenePos() - this->mapToScene(allHandles().at(dragged_handle_));
        handles_before_drag_ = this->mapToScene(handles());
        turning_center_ = this->mapToScene(turningBox().center());
        event->accept();
    }
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override {
        if (dragged_handle_ < 0) {
            Base::mouseMoveEvent(event);
            return;
        }
        const QPointF scene_pos = event->scenePos() - grab_offset_;
        if (dragged_handle_ < handles_before_drag_.size()) {
            moveHandle(dragged_handle_, scene_pos, handles_before_drag_);
            this->outline_.clear();
        } else {
            turnTowards(scene_pos, event->modifiers() & Qt::ShiftModifier);
        }
        this->edited_ = true;
        event->accept();
    }
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override {
        if (dragged_handle_ < 0) {
            Base::mouseReleaseEvent(event);
            return;
        }
        dragged_handle_ = -1;
        event->accept();
    }

    // Size of a screen pixel in scene units: handles look the same at any zoom.
    qreal pixel() const {
        const QGraphicsScene *scene = this->scene();
        return scene && !scene->views().isEmpty() ? 1.0 / scene->views().constFirst()->transform().m11() : 1.0;
    }

private:
    bool hasRotateHandle() const { return this->isSelected() && canTurn(); }
    QPointF rotateHandle() const {
        const QRectF box = turningBox();
        return QPointF(box.center().x(), box.top() - CanvasInternal::kRotateHandleDistance * pixel());
    }
    // The one for turning comes last.
    QPolygonF allHandles() const {
        QPolygonF all = handles();
        if (hasRotateHandle()) all.append(rotateHandle());
        return all;
    }
    // Turns the shape around its middle, so that its top points at `scene_pos`.
    void turnTowards(const QPointF &scene_pos, bool in_steps) {
        const QPointF up = scene_pos - turning_center_;
        if (up.isNull()) return;
        const qreal step = in_steps ? 15.0 : 0.1;
        const qreal degrees = qRadiansToDegrees(std::atan2(up.y(), up.x())) + 90.0;
        this->setRotation(std::remainder(std::round(degrees / step) * step, 360.0));
        // The item itself turns around its anchor, which is not the middle of a text.
        this->setPos(this->pos() + turning_center_ - this->mapToScene(turningBox().center()));
    }

    int dragged_handle_ = -1;
    QPointF grab_offset_;  // From the center of the handle to the mouse
    QPolygonF handles_before_drag_;
    QPointF turning_center_;  // In the scene
};
