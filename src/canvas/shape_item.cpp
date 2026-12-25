#include "canvas/shape_items.hpp"
#include <algorithm>
#include <QRegularExpression>

namespace {
    const QColor kSelectionColor(0x1a, 0x73, 0xe8);

    QRectF handleRect(const QPointF &corner, qreal size) {
        return QRectF(corner.x() - size / 2.0, corner.y() - size / 2.0, size, size);
    }
}

QPolygonF CanvasInternal::hexagonPolygon(qreal radius) {
    QPolygonF poly;
    for (const auto &pt : Hexagon::corners(0.0, 0.0, radius)) poly << QPointF(pt.x, pt.y);
    poly << poly.constFirst();  // Closed, or Qt leaves the pen's tip at this corner out of the bounds
    return poly;
}

QColor CanvasInternal::parseColor(const std::string &name) {
    static const QRegularExpression pattern(
        R"(^\s*rgba?\(\s*([\d.]+)(%?)[\s,]+([\d.]+)(%?)[\s,]+([\d.]+)(%?)(?:[\s,/]+([\d.]+)(%?))?\s*\)\s*$)",
        QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = pattern.match(QString::fromStdString(name));
    if (!match.hasMatch()) return QColor(QString::fromStdString(name));
    const auto channel = [&match](int group) {
        const double value = match.captured(group).toDouble() * (match.captured(group + 1).isEmpty() ? 1.0 : 2.55);
        return qBound(0, qRound(value), 255);
    };
    QColor color(channel(1), channel(3), channel(5));
    if (!match.captured(7).isEmpty()) {
        const double alpha = match.captured(7).toDouble() / (match.captured(8).isEmpty() ? 1.0 : 100.0);
        color.setAlphaF(static_cast<float>(qBound(0.0, alpha, 1.0)));
    }
    return color;
}

// Colors that cannot be shown ("none", gradients) must not reach QPen or QBrush:
// an invalid QColor is painted as solid black.
QPen Canvas::ShapeItem::makePen(const GraphicsObject &model) {
    const QColor color = CanvasInternal::parseColor(model.getStroke());
    if (!color.isValid() || model.getStrokeWidth() <= 0.0) return QPen(Qt::NoPen);
    return QPen(color, model.getStrokeWidth(), Qt::SolidLine, Qt::FlatCap, Qt::SvgMiterJoin);
}

QBrush Canvas::ShapeItem::makeBrush(const GraphicsObject &model) {
    const QColor color = CanvasInternal::parseColor(model.getFill());
    return color.isValid() ? QBrush(color) : QBrush(Qt::NoBrush);
}

int Canvas::ShapeItem::findHandle(const QPolygonF &handles, const QPointF &pos, qreal pixel) {
    if (handles.isEmpty()) return -1;
    // Grab areas overlap on small shapes, so take the nearest handle.
    const auto nearest = std::min_element(handles.begin(), handles.end(), [&pos](const QPointF &a, const QPointF &b) {
        return (a - pos).manhattanLength() < (b - pos).manhattanLength();
    });
    if (!handleRect(*nearest, CanvasInternal::kHandleGrabSize * pixel).contains(pos)) return -1;
    return static_cast<int>(nearest - handles.begin());
}

void Canvas::ShapeItem::drawOutline(QPainter *painter, const QPolygonF &outline) {
    painter->setBrush(Qt::NoBrush);
    QPen pen(kSelectionColor, 1.0, Qt::DashLine);
    pen.setCosmetic(true);  // The same at any zoom
    painter->setPen(pen);
    painter->drawPolygon(outline);
}

void Canvas::ShapeItem::drawHandles(QPainter *painter, const QPolygonF &handles, qreal pixel) {
    QPen pen(kSelectionColor, 1.5);
    pen.setCosmetic(true);
    painter->setPen(pen);
    painter->setBrush(Qt::white);
    for (const QPointF &handle : handles) painter->drawRect(handleRect(handle, CanvasInternal::kHandleSize * pixel));
}

void Canvas::ShapeItem::drawRotateHandle(QPainter *painter, const QPointF &foot, const QPointF &handle, qreal pixel) {
    QPen pen(kSelectionColor, 1.5);
    pen.setCosmetic(true);
    painter->setPen(pen);
    painter->setBrush(Qt::white);
    painter->drawLine(foot, handle);
    painter->drawEllipse(handleRect(handle, CanvasInternal::kHandleSize * pixel));
}

QStyleOptionGraphicsItem Canvas::ShapeItem::withoutSelection(const QStyleOptionGraphicsItem &option) {
    QStyleOptionGraphicsItem result(option);
    result.state &= ~QStyle::State_Selected;
    return result;
}

void Canvas::ShapeItem::addHandlesToPath(QPainterPath &path, const QPolygonF &handles, qreal pixel) {
    // With the default odd-even rule the part of a handle over the shape would be a hole.
    path.setFillRule(Qt::WindingFill);
    for (const QPointF &handle : handles) path.addRect(handleRect(handle, CanvasInternal::kHandleGrabSize * pixel));
}

QRectF Canvas::ShapeItem::boundsWithHandles(const QRectF &bounds, const QPolygonF &handles, qreal pixel) {
    if (handles.isEmpty()) return bounds;
    const qreal margin = CanvasInternal::kHandleGrabSize * pixel / 2.0;
    return bounds.united(handles.boundingRect().adjusted(-margin, -margin, margin, margin));
}
