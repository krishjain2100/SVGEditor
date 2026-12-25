#pragma once

#include "shapes/line.hpp"
#include "canvas/handle_item.hpp"
#include <QGraphicsLineItem>

// Has a handle on each end.
class Canvas::LineItem : public HandleItem<QGraphicsLineItem, Line> {
protected:
    void showGeometry() override;
    void storeGeometry(Line &model) const override;
    void showStyle() override { setPen(makePen(*model_)); }
    QPolygonF handles() const override { return QPolygonF({line().p1(), line().p2()}); }
    void moveHandle(int handle, const QPointF &scene_pos, const QPolygonF &before) override;
};
