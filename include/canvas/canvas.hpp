#pragma once

#include "shapes/graphicsobject.hpp"
#include <QColor>
#include <QFont>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QPointF>
#include <QPolygonF>
#include <QString>
#include <functional>
#include <memory>
#include <vector>

class Document;

// Displays a Document and turns mouse and keyboard input into changes to it. The drawing
// area has no edges.
class Canvas : public QGraphicsView {
    Q_OBJECT

public:
    enum class Tool {
        Select,
        Rectangle,
        RoundedRectangle,
        Circle,
        Line,
        Hexagon,
        Text,
        Freehand
    };

    // The document has to outlive the canvas.
    explicit Canvas(Document *document, QWidget *parent = nullptr);
    ~Canvas() override;

    void setCurrentTool(Tool tool);

    void cutSelection();
    void copySelection();
    void pasteClipboard();
    void deleteSelection();
    void bringToFront() { restackSelection("Bring to Front", true); }
    void sendToBack() { restackSelection("Send to Back", false); }
    void clearSelection() { scene_->clearSelection(); }
    void selectAll();
    // Commits a text edit in progress, if any.
    void finishEditing();
    // Whether finishEditing() would change the document.
    bool hasUncommittedText() const;

    bool hasSelection() const { return !scene_->selectedItems().isEmpty(); }
    bool canFillSelection() const { return findSelected(&GraphicsObject::canFill) != nullptr; }
    bool canRemoveSelectionFill() const { return findSelected(&GraphicsObject::canRemoveFill) != nullptr; }
    bool canStrokeSelection() const { return findSelected(&GraphicsObject::canStroke) != nullptr; }
    bool canSetSelectionFont() const { return findSelected(&GraphicsObject::hasFont) != nullptr; }
    // Style of the first selected shape that has one. A color is invalid if there is none.
    // With nothing selected, all these functions are about the next shape that is drawn.
    QColor selectionFillColor() const;
    QColor selectionStrokeColor() const;
    double selectionStrokeWidth() const;
    QFont selectionFont() const;
    double selectionFontSize() const;  // Not rounded, unlike in the font
    void setSelectionFillColor(const QColor &color) {
        changeSelection("Change Fill", &GraphicsObject::canFill, [&](GraphicsObject &shape) { shape.setFill(color.name().toStdString()); });
    }
    void removeSelectionFill() {
        changeSelection("Remove Fill", &GraphicsObject::canRemoveFill, [](GraphicsObject &shape) { shape.setFill("none"); });
    }
    void setSelectionStrokeColor(const QColor &color) {
        changeSelection("Change Stroke", &GraphicsObject::canStroke, [&](GraphicsObject &shape) { shape.setStroke(color.name().toStdString()); });
    }
    // See Document::replaceShapes() for `merge_id`.
    void setSelectionStrokeWidth(double width, int merge_id = -1) {
        changeSelection("Change Stroke Width", &GraphicsObject::canStroke, [=](GraphicsObject &shape) { shape.setStrokeWidth(width); }, merge_id);
    }

    void setSelectionFontFamily(const QString &family);
    void setSelectionFontSize(double size);
    void setSelectionBold(bool bold);
    void setSelectionItalic(bool italic);

    double zoom() const { return transform().m11(); }
    // 1 is the actual size. Keeps the center in place, or the point under the mouse while drawing.
    void setZoom(double zoom);
    void zoomIn() { setZoom(zoom() * kZoomStep); }
    void zoomOut() { setZoom(zoom() / kZoomStep); }
    // Shows the whole picture, without zooming in further than `max_zoom`.
    void fitDrawing(double max_zoom);
    // Scene rectangle of everything that is drawn.
    QRectF drawingBounds() const;

signals:
    void zoomChanged();
    void textEdited();
    void selectionChanged();
    void toolFinished();
    void escapePressed();
    void deleteRequested();
    // The shape under the mouse, if any, has been selected.
    void menuRequested(const QPoint &global_pos);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    bool viewportEvent(QEvent *event) override;
    void drawForeground(QPainter *painter, const QRectF &rect) override;

private:
    class ShapeItem;
    template <class Base, class Model> class ModelItem;
    template <class Base, class Model> class HandleItem;
    template <class Base, class Model> class ResizableItem;
    class RectItem;
    class EllipseItem;
    class LineItem;
    class PolylineItem;
    class HexagonItem;
    class TextItem;
    static constexpr double kZoomStep = 1.25;
    using Property = bool (GraphicsObject::*)() const;

    // Keep `items_` in step with the shapes of the document.
    void insertItem(size_t index);
    void removeItem(size_t index);
    void updateItem(size_t index);
    void rebuildItems();
    std::unique_ptr<ShapeItem> createItem(ShapeKind kind);
    // Puts what the user changed in the items into the document. False if nothing changed.
    bool commitEdits(const QString &text);

    TextItem *editedTextItem() const;
    std::vector<size_t> selectedIndexes() const;
    void selectRange(size_t first, size_t count);
    // Qt reports every selected shape. Between these calls that becomes one selectionChanged().
    void holdSelectionSignals() { selection_held_ = true; }
    void releaseSelectionSignals();
    void reportSelection();
    void restackSelection(const QString &text, bool to_front);
    // The first selected shape for which `property` is true, or null.
    ShapePtr findSelected(Property property) const;
    // Applies `change` to every selected shape for which `applies_to` is true.
    void changeSelection(const QString &text, Property applies_to, const std::function<void(GraphicsObject &)> &change, int merge_id = -1);
    // Has the style of the next shape drawn with the current tool.
    const std::shared_ptr<GraphicsObject> &prototype() const { return current_tool_ == Tool::Text ? text_prototype_ : shape_prototype_; }
    static std::shared_ptr<GraphicsObject> createShapePrototype();
    static std::shared_ptr<GraphicsObject> createTextPrototype();

    // Lets the user type a new text at `pos`. It is added to the document by commitText().
    void startText(const QPointF &pos);
    void commitText();

    // Smallest drag that draws a shape, in scene units. The same on the screen at any zoom.
    double minSize() const;
    // The shape that releasing the mouse at `end_point` creates, or null if it is too small.
    std::shared_ptr<GraphicsObject> createModelFromDrag(const QPointF &end_point) const;
    void updatePreview(const QPointF &end_point);
    // A freehand stroke has no preview item: Qt would paint all of it again for every new point.
    // drawForeground() shows it instead, and only the part around the new point is repainted.
    void addFreehandPoint(const QPointF &pos);
    // Paints the stroke again from the point `first` to its end.
    void repaintFreehand(qsizetype first);
    void stopDrawing();
    void updateCursor(const QPoint &pos);
    // Keeps the point at `pos`, in the viewport, in place.
    void zoomAt(const QPoint &pos, double zoom);
    void applyZoom(double zoom);
    // Goes back to the Select tool.
    void finishTool();

    Document *document_;
    QGraphicsScene *scene_;
    std::vector<std::unique_ptr<ShapeItem>> items_;  // One per shape, in the same order
    Tool current_tool_ = Tool::Select;
    bool press_deselects_ = false;
    bool selection_held_ = false;
    bool selection_changed_ = false;  // Since it was held
    bool is_drawing_ = false;
    QPointF start_point_;
    QPoint mouse_pos_;  // In the viewport, while drawing
    QPointF zoom_point_;  // What the last zoomAt() kept in place
    QPolygonF freehand_points_;  // Empty unless a stroke is being drawn
    std::unique_ptr<ShapeItem> preview_item_;  // The shape being drawn, unless it is a stroke
    std::unique_ptr<TextItem> new_text_;  // While it is being typed
    std::shared_ptr<GraphicsObject> shape_prototype_ = createShapePrototype();
    std::shared_ptr<GraphicsObject> text_prototype_ = createTextPrototype();
};
