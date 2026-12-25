#pragma once

#include "shapes/polyline.hpp"
#include "canvas/resizable_item.hpp"
#include <QGraphicsPathItem>

class Canvas::PolylineItem : public ResizableItem<QGraphicsPathItem, Polyline> {
public:
    static std::vector<Polyline::Point> toModelPoints(const QPolygonF &points);

protected:
    void showGeometry() override;
    void storeGeometry(Polyline &model) const override;
    QRectF localRect() const override { return local_rect_; }
    void resizeTo(const QRectF &scene_rect) override;

private:
    void setLocalPoints(const QPolygonF &points);

    QPolygonF local_points_;  // Relative to the top-left corner, which is pos()
    QRectF local_rect_;  // Around the points; Qt asks for it all the time
};
