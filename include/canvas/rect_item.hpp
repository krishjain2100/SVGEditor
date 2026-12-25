#pragma once

#include "shapes/rectangle.hpp"
#include "canvas/resizable_item.hpp"
#include <QGraphicsRectItem>

class Canvas::RectItem : public ResizableItem<QGraphicsRectItem, Rectangle> {
protected:
    void showGeometry() override { resizeTo(QRectF(model_->getX(), model_->getY(), model_->getWidth(), model_->getHeight())); }
    void storeGeometry(Rectangle &model) const override;
    QRectF localRect() const override { return rect(); }
    void resizeTo(const QRectF &scene_rect) override;
    void paintShape(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
};
