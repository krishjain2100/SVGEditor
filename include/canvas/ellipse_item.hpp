#pragma once

#include "shapes/circle.hpp"
#include "canvas/resizable_item.hpp"
#include <QGraphicsEllipseItem>

class Canvas::EllipseItem : public ResizableItem<QGraphicsEllipseItem, Circle> {
protected:
    void showGeometry() override;
    void storeGeometry(Circle &model) const override;
    QRectF localRect() const override { return rect(); }
    void resizeTo(const QRectF &scene_rect) override;
    qreal aspect() const override { return 1.0; }
};
