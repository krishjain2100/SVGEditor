#include "document/document.hpp"
#include "canvas/shape_items.hpp"

void Canvas::changeSelection(const QString &text, Property applies_to, const std::function<void(GraphicsObject &)> &change, int merge_id) {
    const auto applies = [applies_to](const GraphicsObject &shape) { return (shape.*applies_to)(); };
    if (new_text_) {  // Restyled while it is being typed
        const auto changed = new_text_->currentModel()->clone();
        if (applies(*changed)) {
            change(*changed);
            change(*text_prototype_);
            new_text_->setModel(changed);
        }
        emit selectionChanged();
        return;
    }
    finishEditing();
    const auto indexes = selectedIndexes();
    if (indexes.empty()) {
        if (applies(*prototype())) change(*prototype());
        emit selectionChanged();
        return;
    }
    std::map<size_t, ShapePtr> changes;
    for (const size_t index : indexes) {
        const ShapePtr &shape = document_->shapes()[index];
        if (!applies(*shape)) continue;
        const auto changed = shape->clone();
        change(*changed);
        if (!changed->hasStyleOf(*shape)) changes[index] = changed;
    }
    document_->replaceShapes(text, changes, merge_id);
    emit selectionChanged();
}

std::shared_ptr<GraphicsObject> Canvas::createShapePrototype() {
    const auto shape = std::make_shared<Rectangle>();
    shape->setStroke("black");
    shape->setStrokeWidth(2.0);
    shape->setFill("lightblue");
    return shape;
}

ShapePtr Canvas::findSelected(Property property) const {
    const auto has = [property](const ShapePtr &shape) { return ((*shape).*property)(); };
    if (new_text_) return has(new_text_->model()) ? new_text_->model() : nullptr;
    bool any_selected = false;
    for (const auto &item : items_) {
        if (!item->graphicsItem()->isSelected()) continue;
        if (has(item->model())) return item->model();
        any_selected = true;
    }
    return !any_selected && has(prototype()) ? prototype() : nullptr;
}

QColor Canvas::selectionFillColor() const {
    const auto model = findSelected(&GraphicsObject::canFill);
    return model ? CanvasInternal::parseColor(model->getFill()) : QColor();
}

QColor Canvas::selectionStrokeColor() const {
    const auto model = findSelected(&GraphicsObject::canStroke);
    return model ? CanvasInternal::parseColor(model->getStroke()) : QColor();
}

double Canvas::selectionStrokeWidth() const {
    const auto model = findSelected(&GraphicsObject::canStroke);
    return model ? model->getStrokeWidth() : 0.0;
}

QFont Canvas::selectionFont() const {
    const auto model = findSelected(&GraphicsObject::hasFont);
    return model ? CanvasInternal::fontFor(static_cast<const TextShape &>(*model)) : QFont();
}

double Canvas::selectionFontSize() const {
    const auto model = findSelected(&GraphicsObject::hasFont);
    return model ? static_cast<const TextShape &>(*model).getFontSize() : 0.0;
}

// Only texts have a font, so the casts are safe.
void Canvas::setSelectionFontFamily(const QString &family) {
    changeSelection("Change Font", &GraphicsObject::hasFont, [&](GraphicsObject &shape) { static_cast<TextShape &>(shape).setFontFamily(family.toStdString()); });
}

void Canvas::setSelectionFontSize(double size) {
    changeSelection("Change Font Size", &GraphicsObject::hasFont, [=](GraphicsObject &shape) { static_cast<TextShape &>(shape).setFontSize(size); });
}

void Canvas::setSelectionBold(bool bold) {
    changeSelection("Change Bold", &GraphicsObject::hasFont, [=](GraphicsObject &shape) { static_cast<TextShape &>(shape).setFontWeight(bold ? "bold" : ""); });
}

void Canvas::setSelectionItalic(bool italic) {
    changeSelection("Change Italic", &GraphicsObject::hasFont, [=](GraphicsObject &shape) { static_cast<TextShape &>(shape).setFontStyle(italic ? "italic" : ""); });
}
