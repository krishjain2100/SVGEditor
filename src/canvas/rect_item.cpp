#include "canvas/shape_items.hpp"

void Canvas::RectItem::resizeTo(const QRectF &scene_rect) {
    setPos(scene_rect.topLeft());
    setRect(0.0, 0.0, scene_rect.width(), scene_rect.height());
}

void Canvas::RectItem::storeGeometry(Rectangle &model) const {
    model.setX(pos().x());
    model.setY(pos().y());
    model.setWidth(rect().width());
    model.setHeight(rect().height());
}

// QGraphicsRectItem cannot draw rounded corners.
void Canvas::RectItem::paintShape(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) {
    painter->setPen(pen());
    painter->setBrush(brush());
    painter->drawRoundedRect(rect(), model_->getRx(), model_->getRy());
}
