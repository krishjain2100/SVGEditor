#include "canvas/shape_items.hpp"

void Canvas::EllipseItem::showGeometry() {
    const qreal radius = model_->getR();
    resizeTo(QRectF(model_->getCx() - radius, model_->getCy() - radius, 2.0 * radius, 2.0 * radius));
}

void Canvas::EllipseItem::resizeTo(const QRectF &scene_rect) {
    setPos(scene_rect.topLeft());
    setRect(0.0, 0.0, scene_rect.width(), scene_rect.height());
}

void Canvas::EllipseItem::storeGeometry(Circle &model) const {
    const qreal radius = rect().width() / 2.0;
    model.setR(radius);
    model.setCx(pos().x() + radius);
    model.setCy(pos().y() + radius);
}
