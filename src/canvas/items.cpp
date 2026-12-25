#include "document/document.hpp"
#include "canvas/shape_items.hpp"
#include <QGraphicsScene>

std::unique_ptr<Canvas::ShapeItem> Canvas::createItem(ShapeKind kind) {
    // No default case: the compiler then warns here when a new kind is added.
    switch (kind) {
        case ShapeKind::Rectangle: return std::make_unique<RectItem>();
        case ShapeKind::Circle: return std::make_unique<EllipseItem>();
        case ShapeKind::Line: return std::make_unique<LineItem>();
        case ShapeKind::Polyline: return std::make_unique<PolylineItem>();
        case ShapeKind::Hexagon: return std::make_unique<HexagonItem>();
        case ShapeKind::Text: return std::make_unique<TextItem>(this);
    }
    return nullptr;
}

void Canvas::insertItem(size_t index) {
    const ShapePtr &shape = document_->shapes()[index];
    auto item = createItem(shape->getKind());
    item->setModel(shape);
    scene_->addItem(item->graphicsItem());
    items_.insert(items_.begin() + static_cast<std::ptrdiff_t>(index), std::move(item));
    // Keep z-values strictly increasing so the scene stacks items like the document.
    for (size_t i = index; i < items_.size(); ++i) {
        const qreal below = i > 0 ? items_[i - 1]->graphicsItem()->zValue() : 0.0;
        if (items_[i]->graphicsItem()->zValue() > below) break;
        items_[i]->graphicsItem()->setZValue(below + 1.0);
    }
}

void Canvas::removeItem(size_t index) {
    // Deleting an item also removes it from the scene, which may emit selectionChanged.
    // Take it out of the list first, so that listeners only find complete items there.
    const auto position = items_.begin() + static_cast<std::ptrdiff_t>(index);
    const std::unique_ptr<ShapeItem> item = std::move(*position);
    items_.erase(position);
}

void Canvas::updateItem(size_t index) { items_[index]->setModel(document_->shapes()[index]); }

void Canvas::rebuildItems() {
    stopDrawing();
    scene_->clearSelection();
    new_text_.reset();
    items_.clear();
    centerOn(document_->page().center());
    for (size_t i = 0; i < document_->shapes().size(); ++i) insertItem(i);
}

bool Canvas::commitEdits(const QString &text) {
    if (editedTextItem()) return false;  // Committed as a whole when the edit ends
    std::map<size_t, ShapePtr> changes;
    for (size_t i = 0; i < items_.size(); ++i) {
        if (const ShapePtr edited = items_[i]->editedModel()) changes[i] = edited;
    }
    document_->replaceShapes(text, changes);
    return !changes.empty();
}
