#pragma once

#include "shapes/textshape.hpp"
#include "canvas/handle_item.hpp"
#include <QFontMetricsF>
#include <QGraphicsTextItem>

// Dragging moves the text; double-clicking edits it until Enter, Escape or a click elsewhere.
// Its size depends on the font, so it has no handles for resizing.
class Canvas::TextItem : public HandleItem<QGraphicsTextItem, TextShape> {
public:
    explicit TextItem(Canvas *canvas);

    bool isEditing() const { return editing_; }
    Qt::CursorShape cursorAt(const QPointF &scene_pos) const override { return editing_ ? Qt::IBeamCursor : HandleItem::cursorAt(scene_pos); }
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    void startEditing();
    void finishEditing();
    QRectF bounds() const override { return mapRectToScene(turningBox()); }

protected:
    void showGeometry() override;
    void showStyle() override;
    void storeGeometry(TextShape &model) const override;
    QPointF anchorPoint() const override { return {0.0, ascent()}; }
    QPolygonF handles() const override { return {}; }
    void moveHandle(int, const QPointF &, const QPolygonF &) override {}
    bool canTurn() const override { return !editing_; }
    QRectF turningBox() const override { return QGraphicsTextItem::boundingRect(); }
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    void handleTextChanged();
    // SVG positions text by its baseline, QGraphicsTextItem by its top edge.
    qreal ascent() const { return QFontMetricsF(font()).ascent(); }

    Canvas *canvas_;
    bool editing_ = false;
    bool was_empty_ = true;  // Before the last change of the text
};
