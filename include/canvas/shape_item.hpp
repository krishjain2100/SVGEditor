#pragma once

#include "canvas/canvas.hpp"
#include <QBrush>
#include <QColor>
#include <QFont>
#include <QGraphicsItem>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPolygonF>
#include <QRectF>
#include <QStyleOptionGraphicsItem>
#include <memory>
#include <string>

class TextShape;

namespace CanvasInternal {
    // In screen pixels:
    constexpr qreal kMinSize = 5.0;          // Smaller drags are slips of the hand
    constexpr qreal kHandleSize = 10.0;      // As drawn
    constexpr qreal kHandleGrabSize = 16.0;  // Reacts to the mouse
    constexpr qreal kRotateHandleDistance = 26.0;  // Above the shape
    constexpr qreal kTopZ = 1e9;  // Above all shapes of the document

    QPolygonF hexagonPolygon(qreal radius);
    QFont fontFor(const TextShape &text);
    // Understands everything QColor does plus rgb()/rgba(). Invalid if unknown.
    QColor parseColor(const std::string &name);
}

// Displays one shape of the document. The user moves, resizes or edits the item;
// the canvas then puts editedModel() into the document.
class Canvas::ShapeItem {
public:
    virtual ~ShapeItem() = default;
    virtual ShapePtr model() const = 0;
    // `shape` has to be of the kind this item was created for.
    virtual void setModel(const ShapePtr &shape) = 0;
    // The shape as the user changed it, or null if it is still the same.
    virtual ShapePtr editedModel() const = 0;

    // Scene rectangle of all that is drawn, including the pen but not the handles.
    virtual QRectF bounds() const = 0;
    // Mouse cursor to show at `scene_pos`, which is on the item.
    virtual Qt::CursorShape cursorAt(const QPointF &) const { return Qt::SizeAllCursor; }

    virtual QGraphicsItem *graphicsItem() = 0;

    static QPen makePen(const GraphicsObject &model);

protected:
    static QBrush makeBrush(const GraphicsObject &model);

    // Helpers for the resize handles, which are centered on the points of `handles`.
    // `pixel` is the size of a screen pixel in scene units.
    // Index of the handle that a click at `pos` grabs, or -1.
    static int findHandle(const QPolygonF &handles, const QPointF &pos, qreal pixel);
    static void drawHandles(QPainter *painter, const QPolygonF &handles, qreal pixel);
    // A round one at `handle`, connected to the shape at `foot`.
    static void drawRotateHandle(QPainter *painter, const QPointF &foot, const QPointF &handle, qreal pixel);
    // Use with withoutSelection(), because Qt would draw its own outline around
    // boundingRect(), which includes the grab areas.
    static void drawOutline(QPainter *painter, const QPolygonF &outline);
    static QStyleOptionGraphicsItem withoutSelection(const QStyleOptionGraphicsItem &option);
    static void addHandlesToPath(QPainterPath &path, const QPolygonF &handles, qreal pixel);
    static QRectF boundsWithHandles(const QRectF &bounds, const QPolygonF &handles, qreal pixel);
};
