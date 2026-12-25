#include "document/document.hpp"
#include "canvas/shape_items.hpp"
#include <QGraphicsScene>

namespace {
    constexpr double kPasteOffset = 10.0;
}

void Canvas::selectAll() {
    finishTool();
    selectRange(0, items_.size());
}

std::vector<size_t> Canvas::selectedIndexes() const {
    std::vector<size_t> result;
    for (size_t i = 0; i < items_.size(); ++i) {
        if (items_[i]->graphicsItem()->isSelected()) result.push_back(i);
    }
    return result;
}

void Canvas::copySelection() {
    finishEditing();
    document_->copy(selectedIndexes());
}

void Canvas::cutSelection() {
    copySelection();
    deleteSelection();
}

void Canvas::deleteSelection() {
    finishEditing();
    document_->removeShapes("Delete", selectedIndexes());
}

void Canvas::pasteClipboard() {
    finishEditing();
    if (document_->clipboard().empty()) return;
    // Select the pasted shapes, ready to be dragged.
    finishTool();
    const size_t first = items_.size();
    document_->paste({kPasteOffset, kPasteOffset});
    selectRange(first, items_.size() - first);
}

void Canvas::selectRange(size_t first, size_t count) {
    holdSelectionSignals();
    clearSelection();
    for (size_t i = first; i < first + count; ++i) items_[i]->graphicsItem()->setSelected(true);
    releaseSelectionSignals();
}

void Canvas::reportSelection() {
    if (selection_held_) selection_changed_ = true;
    else emit selectionChanged();
}

void Canvas::releaseSelectionSignals() {
    selection_held_ = false;
    if (selection_changed_) emit selectionChanged();
    selection_changed_ = false;
}

void Canvas::restackSelection(const QString &text, bool to_front) {
    finishEditing();
    const auto indexes = selectedIndexes();
    if (indexes.empty()) return;
    selectRange(document_->restack(text, indexes, to_front), indexes.size());
}

Canvas::TextItem *Canvas::editedTextItem() const {
    auto *item = dynamic_cast<TextItem *>(scene_->focusItem());
    return item && item->isEditing() ? item : nullptr;
}

void Canvas::finishEditing() {
    if (new_text_) new_text_->finishEditing();
    if (auto *item = editedTextItem()) item->finishEditing();
}

bool Canvas::hasUncommittedText() const {
    if (new_text_) return !new_text_->toPlainText().trimmed().isEmpty();
    const auto *item = editedTextItem();
    return item && item->editedModel();
}
