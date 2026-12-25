#include "window/icons.hpp"
#include "canvas/shape_item.hpp"
#include <algorithm>

namespace {
    constexpr QSize kSize(24, 24);
    constexpr int kScale = 3;  // Enough for high resolution screens

    template <class Draw>
    QIcon drawIcon(const QSize &size, const Draw &draw) {
        QPixmap pixmap(size * kScale);
        pixmap.setDevicePixelRatio(kScale);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        draw(painter);
        painter.end();
        return QIcon(pixmap);
    }
}

QIcon Icons::tool(Canvas::Tool tool, const QColor &color) {
    return drawIcon(kSize, [&](QPainter &painter) {
        painter.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPainterPath path;
        switch (tool) {
            case Canvas::Tool::Select:
                painter.setBrush(color);
                path.addPolygon(QPolygonF({{6, 3}, {6, 18}, {10, 14.5}, {12.5, 20}, {15, 19}, {12.5, 13.5}, {17.5, 13.5}, {6, 3}}));
                break;
            case Canvas::Tool::Rectangle: path.addRect(3, 5, 18, 14); break;
            case Canvas::Tool::RoundedRectangle: path.addRoundedRect(3, 5, 18, 14, 5, 5); break;
            case Canvas::Tool::Circle: path.addEllipse(3, 3, 18, 18); break;
            case Canvas::Tool::Line:
                path.moveTo(4, 20);
                path.lineTo(20, 4);
                break;
            case Canvas::Tool::Hexagon:
                path.addPolygon(CanvasInternal::hexagonPolygon(10).translated(12, 12));
                path.closeSubpath();
                break;
            case Canvas::Tool::Text:
                path.moveTo(5, 5);
                path.lineTo(19, 5);
                path.moveTo(12, 5);
                path.lineTo(12, 20);
                break;
            case Canvas::Tool::Freehand:
                path.moveTo(3, 17);
                path.cubicTo(8, -3, 11, 10, 11, 14);
                path.cubicTo(11, 22, 17, 18, 21, 7);
                break;
        }
        painter.drawPath(path);
    });
}

QIcon Icons::swatch(const QColor &color) {
    return drawIcon(kSize, [&](QPainter &painter) {
        const QRectF square(3, 3, 18, 18);
        painter.setPen(QPen(Qt::gray, 1.5));
        painter.setBrush(color.isValid() ? color : QColor(Qt::white));
        painter.drawRoundedRect(square, 3, 3);
        if (color.isValid()) return;
        painter.setPen(QPen(Qt::red, 1.8));
        painter.drawLine(QPointF(5.5, 18.5), QPointF(18.5, 5.5));
    });
}

QIcon Icons::stroke(double width, const QColor &color, const QSize &size) {
    return drawIcon(size, [&](QPainter &painter) {
        if (width <= 0.0) return;
        const double middle = size.height() / 2.0;
        painter.setPen(QPen(color, std::min(width, size.height() - 4.0), Qt::SolidLine, Qt::FlatCap));
        painter.drawLine(QPointF(2.0, middle), QPointF(size.width() - 2.0, middle));
    });
}

QIcon Icons::stacking(bool front, const QColor &color) {
    return drawIcon(kSize, [&](QPainter &painter) {
        QPainterPath back;
        back.addRect(3, 3, 12, 12);
        QPainterPath gap;  // Keeps the squares apart
        gap.addRect(7, 7, 16, 16);
        painter.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(front ? Qt::NoBrush : QBrush(color));
        painter.drawPath(back.subtracted(gap));
        painter.setBrush(front ? QBrush(color) : Qt::NoBrush);
        painter.drawRect(10, 10, 11, 11);
    });
}

QIcon Icons::history(bool undo, const QColor &color) {
    return drawIcon(kSize, [&](QPainter &painter) {
        if (!undo) {  // Mirrored
            painter.translate(kSize.width(), 0);
            painter.scale(-1, 1);
        }
        QPainterPath path;
        path.moveTo(9, 4);
        path.lineTo(4, 9);
        path.lineTo(9, 14);
        path.moveTo(4, 9);
        path.lineTo(14, 9);
        path.cubicTo(21, 9, 21, 19, 14, 19);
        path.lineTo(9, 19);
        painter.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawPath(path);
    });
}
