#include "document/document.hpp"
#include "canvas/shape_items.hpp"
#include <QFocusEvent>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QTextDocument>
#include <algorithm>

namespace {
    // Style of the first text, later ones take the style chosen last.
    constexpr double kNewTextSize = 24.0;
    // Without a font in the file, every viewer would use a different one.
    constexpr const char *kNewTextFont = "Arial";

    QFont::Weight fontWeight(const QString &weight) {
        if (weight == "bold" || weight == "bolder") return QFont::Bold;
        if (weight == "lighter") return QFont::Light;
        bool is_number = false;
        const int number = weight.toInt(&is_number);
        return is_number ? static_cast<QFont::Weight>(qBound(1, number, 1000)) : QFont::Normal;
    }
}

QFont CanvasInternal::fontFor(const TextShape &text) {
    QFont font;
    QStringList families;
    for (QString family : QString::fromStdString(text.getFontFamily()).split(',', Qt::SkipEmptyParts)) {
        family = family.remove('"').remove('\'').trimmed();
        // These are kinds of fonts, not names.
        if (family == "serif") font.setStyleHint(QFont::Serif);
        else if (family == "sans-serif") font.setStyleHint(QFont::SansSerif);
        else if (family == "monospace") font.setStyleHint(QFont::Monospace);
        if (family == "serif" || family == "sans-serif" || family == "monospace") family = font.defaultFamily();
        families.append(family);
    }
    if (!families.isEmpty()) font.setFamilies(families);
    font.setPixelSize(std::max(1, qRound(text.getFontSize())));  // SVG sizes are pixels, not points
    font.setWeight(fontWeight(QString::fromStdString(text.getFontWeight())));
    font.setItalic(text.getFontStyle() == "italic" || text.getFontStyle() == "oblique");
    return font;
}

std::shared_ptr<GraphicsObject> Canvas::createTextPrototype() {
    const auto text = std::make_shared<TextShape>(0.0, 0.0, "", kNewTextSize);
    text->setFontFamily(kNewTextFont);
    return text;
}

Canvas::TextItem::TextItem(Canvas *canvas) : canvas_(canvas) {
    document()->setDocumentMargin(0.0);
    setAcceptHoverEvents(false);  // Only for links, but would make Qt look for items on every mouse move
    QObject::connect(document(), &QTextDocument::contentsChanged, this, &Canvas::TextItem::handleTextChanged);
}

void Canvas::TextItem::showGeometry() {
    const QString text = QString::fromStdString(model_->getText());
    setFont(CanvasInternal::fontFor(*model_));
    if (toPlainText() != text) setPlainText(text);
    setPos(model_->getX(), model_->getY() - ascent());
}

void Canvas::TextItem::showStyle() {
    const QColor color = CanvasInternal::parseColor(model_->getFill());
    setDefaultTextColor(color.isValid() ? color : Qt::transparent);
}

void Canvas::TextItem::storeGeometry(TextShape &model) const {
    model.setX(pos().x());
    model.setY(pos().y() + ascent());
    model.setText(toPlainText().toStdString());
}

void Canvas::TextItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) {
    QStyleOptionGraphicsItem plain = withoutSelection(*option);
    plain.state &= ~QStyle::State_HasFocus;  // Qt would draw a black frame
    plain.exposedRect = turningBox();  // Without the handle, or letters could leave traces outside
    QGraphicsTextItem::paint(painter, &plain, widget);
    if (editing_ && toPlainText().isEmpty()) {
        painter->setPen(Qt::gray);
        painter->setFont(font());
        painter->drawText(QPointF(0.0, ascent()), "Type here");
    } else if (isSelected()) {
        drawOutline(painter, QPolygonF(turningBox()));
        paintRotateHandle(painter);
    }
}

void Canvas::TextItem::startEditing() {
    if (editing_) return;
    prepareGeometryChange();  // The handle goes away
    editing_ = true;
    canvas_->viewport()->update();  // Shows the hint
    setFlag(QGraphicsItem::ItemIsMovable, false);
    setTextInteractionFlags(Qt::TextEditorInteraction);
    setSelected(true);
    setFocus(Qt::MouseFocusReason);
}

void Canvas::TextItem::finishEditing() {
    if (!editing_) return;
    prepareGeometryChange();
    editing_ = false;  // First, because dropping the focus below calls this again

    // SVG text is a single line, and clearing the text is treated as cancelling.
    QString text = toPlainText().simplified();
    if (text.isEmpty()) text = QString::fromStdString(model_->getText());
    setPlainText(text);  // Also drops formatting from pasted rich text
    setTextInteractionFlags(Qt::NoTextInteraction);
    setFlag(QGraphicsItem::ItemIsMovable, true);

    canvas_->commitText();
}

void Canvas::TextItem::handleTextChanged() {
    edited_ = true;
    outline_.clear();
    const bool is_empty = toPlainText().isEmpty();
    // The hint for an empty text is larger than the item. Otherwise Qt repaints enough, and
    // repainting everything for every letter would be slow in a full drawing.
    if (is_empty || was_empty_) canvas_->viewport()->update();
    was_empty_ = is_empty;
    if (editing_) emit canvas_->textEdited();
}

void Canvas::TextItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) {
    startEditing();
    QGraphicsTextItem::mouseDoubleClickEvent(event);
}

void Canvas::TextItem::keyPressEvent(QKeyEvent *event) {
    const int key = event->key();
    if (editing_ && (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Escape)) {
        finishEditing();
        event->accept();
        return;
    }
    QGraphicsTextItem::keyPressEvent(event);
}

void Canvas::TextItem::focusOutEvent(QFocusEvent *event) {
    QGraphicsTextItem::focusOutEvent(event);
    if (event->reason() != Qt::PopupFocusReason) finishEditing();
}

void Canvas::startText(const QPointF &pos) {
    finishTool();
    const auto text = text_prototype_->clone();
    text->translate(pos.x(), pos.y());
    new_text_ = std::make_unique<TextItem>(this);
    new_text_->setModel(text);
    new_text_->setZValue(CanvasInternal::kTopZ);
    scene_->addItem(new_text_.get());
    // The first line is centered on the click.
    new_text_->moveBy(0.0, pos.y() - new_text_->bounds().center().y());
    setFocus();
    new_text_->startEditing();
    emit selectionChanged();
}

void Canvas::commitText() {
    commitEdits("Edit Text");
    if (TextItem *item = new_text_.release()) {
        if (!item->toPlainText().isEmpty()) {
            document_->addShapes("Add Text", {item->currentModel()});
            items_.back()->graphicsItem()->setSelected(true);
        }
        // Not deleted at once, because this is called from its event handlers.
        item->setSelected(false);
        item->hide();
        item->deleteLater();
        emit selectionChanged();
    }
    emit textEdited();
}
