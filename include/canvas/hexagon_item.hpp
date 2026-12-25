#pragma once

#include "shapes/hexagon.hpp"
#include "canvas/resizable_item.hpp"
#include <QGraphicsPolygonItem>
#include <cmath>

class Canvas::HexagonItem : public ResizableItem<QGraphicsPolygonItem, Hexagon> {
protected:
    void showGeometry() override;
    void storeGeometry(Hexagon &model) const override;
    QRectF localRect() const override { return polygon().boundingRect(); }
    void resizeTo(const QRectF &scene_rect) override;
    qreal aspect() const override { return std::sqrt(3.0) / 2.0; }
};
