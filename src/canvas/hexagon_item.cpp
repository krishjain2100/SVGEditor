#include "canvas/shape_items.hpp"

// pos() is the center of the hexagon.
void Canvas::HexagonItem::showGeometry() {
    setPolygon(CanvasInternal::hexagonPolygon(model_->getR()));
    setPos(model_->getCx(), model_->getCy());
}

void Canvas::HexagonItem::resizeTo(const QRectF &scene_rect) {
    setPos(scene_rect.center());
    setPolygon(CanvasInternal::hexagonPolygon(scene_rect.width() / 2.0));
}

void Canvas::HexagonItem::storeGeometry(Hexagon &model) const {
    model.setCx(pos().x());
    model.setCy(pos().y());
    model.setR(localRect().width() / 2.0);
}
