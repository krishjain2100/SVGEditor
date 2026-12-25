#include "canvas/shape_items.hpp"
#include <algorithm>

void Canvas::LineItem::showGeometry() {
    setPos(0.0, 0.0);
    setLine(QLineF(model_->getX1(), model_->getY1(), model_->getX2(), model_->getY2()));
}

void Canvas::LineItem::storeGeometry(Line &model) const {
    const QLineF l = line().translated(pos());
    model.setX1(l.x1());
    model.setY1(l.y1());
    model.setX2(l.x2());
    model.setY2(l.y2());
}

void Canvas::LineItem::moveHandle(int handle, const QPointF &scene_pos, const QPolygonF &) {
    QLineF changed = line();
    if (handle == 0) changed.setP1(mapFromScene(scene_pos));
    else changed.setP2(mapFromScene(scene_pos));
    // A line that is already shorter can still be made longer.
    if (changed.length() >= std::min(line().length(), CanvasInternal::kMinSize * pixel())) setLine(changed);
}
