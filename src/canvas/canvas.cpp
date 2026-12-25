#include "document/document.hpp"
#include "canvas/shape_items.hpp"
#include <QGraphicsScene>

namespace {
    // Far enough to never be reached, but scroll positions still fit in an int at any zoom.
    constexpr double kEndless = 1e7;
}

Canvas::Canvas(Document *document, QWidget *parent)
    : QGraphicsView(parent), document_(document), scene_(new QGraphicsScene(this)) {
    setScene(scene_);
    scene_->setSceneRect(-kEndless, -kEndless, 2.0 * kEndless, 2.0 * kEndless);
    setBackgroundBrush(Qt::white);
    // They would say nothing useful about such an area.
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setRenderHint(QPainter::Antialiasing);
    setDragMode(QGraphicsView::RubberBandDrag);
    setViewportUpdateMode(QGraphicsView::BoundingRectViewportUpdate);
    viewport()->setMouseTracking(true);  // For updateCursor()
    // The bounds of selected items depend on the zoom, so the scene must not remember them.
    scene_->setItemIndexMethod(QGraphicsScene::NoIndex);

    connect(scene_, &QGraphicsScene::selectionChanged, this, &Canvas::reportSelection);
    connect(document_, &Document::changeStarted, this, &Canvas::holdSelectionSignals);
    connect(document_, &Document::changeFinished, this, &Canvas::releaseSelectionSignals);
    connect(document_, &Document::shapeInserted, this, &Canvas::insertItem);
    connect(document_, &Document::shapeRemoved, this, &Canvas::removeItem);
    connect(document_, &Document::shapeReplaced, this, &Canvas::updateItem);
    connect(document_, &Document::contentReplaced, this, &Canvas::rebuildItems);
    rebuildItems();
}

Canvas::~Canvas() {
    // Listeners may already be partly destroyed, and the scene outlives this part of the canvas.
    blockSignals(true);
    scene_->disconnect(this);
}

void Canvas::setCurrentTool(Tool tool) {
    finishEditing();
    stopDrawing();
    current_tool_ = tool;
    viewport()->setCursor(tool == Tool::Select ? Qt::ArrowCursor : tool == Tool::Text ? Qt::IBeamCursor : Qt::CrossCursor);
}

void Canvas::finishTool() {
    setCurrentTool(Tool::Select);
    emit toolFinished();
}
