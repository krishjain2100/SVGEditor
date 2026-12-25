#include "canvas/shape_items.hpp"

void Canvas::PolylineItem::showGeometry() {
    QPolygonF points;
    points.reserve(static_cast<qsizetype>(model_->getPoints().size()));
    for (const auto &pt : model_->getPoints()) points.append(QPointF(pt.x, pt.y));
    const QPointF origin = points.boundingRect().topLeft();
    setPos(origin);
    setLocalPoints(points.translated(-origin));
}

void Canvas::PolylineItem::resizeTo(const QRectF &scene_rect) {
    const QSizeF size = localRect().size();
    const qreal scale_x = size.width() > 0.0 ? scene_rect.width() / size.width() : 1.0;
    const qreal scale_y = size.height() > 0.0 ? scene_rect.height() / size.height() : 1.0;
    QPolygonF points = local_points_;
    for (QPointF &pt : points) pt = QPointF(pt.x() * scale_x, pt.y() * scale_y);
    setPos(scene_rect.topLeft());
    setLocalPoints(points);
}

void Canvas::PolylineItem::setLocalPoints(const QPolygonF &points) {
    local_points_ = points;
    local_rect_ = points.boundingRect();
    QPainterPath path;
    path.addPolygon(local_points_);
    setPath(path);
}

void Canvas::PolylineItem::storeGeometry(Polyline &model) const { model.setPoints(toModelPoints(local_points_.translated(pos()))); }

std::vector<Polyline::Point> Canvas::PolylineItem::toModelPoints(const QPolygonF &points) {
    std::vector<Polyline::Point> result;
    result.reserve(static_cast<size_t>(points.size()));
    for (const QPointF &pt : points) result.push_back({pt.x(), pt.y()});
    return result;
}
