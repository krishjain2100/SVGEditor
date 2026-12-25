#include "window/icons.hpp"
#include "window/mainwindow.hpp"
#include <QActionGroup>
#include <QEvent>
#include <QStatusBar>
#include <QToolBar>

void MainWindow::createToolBar() {
    tools_ = new QActionGroup(this);
    select_action_ = addTool(Canvas::Tool::Select, "Select", "V", "Click a shape to select it, drag to move it");
    addTool(Canvas::Tool::Rectangle, "Rectangle", "R", "Drag to draw a rectangle");
    addTool(Canvas::Tool::RoundedRectangle, "Rounded", "U", "Drag to draw a rounded rectangle");
    addTool(Canvas::Tool::Circle, "Circle", "C", "Drag from the center to draw a circle");
    addTool(Canvas::Tool::Hexagon, "Hexagon", "H", "Drag from the center to draw a hexagon");
    addTool(Canvas::Tool::Line, "Line", "L", "Drag to draw a line");
    addTool(Canvas::Tool::Freehand, "Freehand", "F", "Drag to draw a freehand stroke");
    addTool(Canvas::Tool::Text, "Text", "T", "Click anywhere and type");
    select_action_->setChecked(true);

    auto *bar = new QToolBar("Tools", this);
    bar->setMovable(false);
    bar->setIconSize(QSize(24, 24));
    bar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    bar->setStyleSheet(QString(kFlatButtons) + "QToolButton { border-radius: 6px; margin: 1px; }");
    bar->addActions(tools_->actions());
    // Equal widths, so that the highlight of the active tool does not change size.
    for (auto *action : tools_->actions()) bar->widgetForAction(action)->setMinimumWidth(76);
    addToolBar(Qt::LeftToolBarArea, bar);
    // The style bar continues where the drawing area begins.
    constexpr int kSeparator = 8;
    history_buttons_->setFixedWidth(bar->sizeHint().width() - kSeparator);
    updateToolIcons();
}

QAction *MainWindow::addTool(Canvas::Tool tool, const QString &label, const QString &key, const QString &status_tip) {
    QAction *action = tools_->addAction(label);
    action->setCheckable(true);
    action->setData(static_cast<int>(tool));
    action->setShortcut(QKeySequence(key));
    action->setStatusTip(status_tip);
    action->setToolTip(status_tip + " (" + key + ")");
    connect(action, &QAction::triggered, this, [this, tool] { setActiveTool(tool); });
    return action;
}

void MainWindow::updateToolIcons() {
    const QColor color = palette().color(QPalette::ButtonText);
    for (auto *action : tools_->actions()) action->setIcon(Icons::tool(static_cast<Canvas::Tool>(action->data().toInt()), color));
    undo_action_->setIcon(Icons::history(true, color));
    redo_action_->setIcon(Icons::history(false, color));
    front_action_->setIcon(Icons::stacking(true, color));
    back_action_->setIcon(Icons::stacking(false, color));
}

void MainWindow::changeEvent(QEvent *event) {
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::PaletteChange && tools_) updateToolIcons();  // Light or dark mode
}

void MainWindow::setActiveTool(Canvas::Tool tool) {
    if (tool != Canvas::Tool::Select) canvas_->clearSelection();
    canvas_->setCurrentTool(tool);
    updateUIState();
    statusBar()->showMessage(tools_->checkedAction()->statusTip());
}

void MainWindow::handleEscape() {
    select_action_->setChecked(true);
    canvas_->setCurrentTool(Canvas::Tool::Select);
    canvas_->clearSelection();
    updateUIState();
    statusBar()->clearMessage();
}
