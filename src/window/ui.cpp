#include "window/mainwindow.hpp"
#include <QFileInfo>
#include <QMenuBar>
#include <QStatusBar>
#include <QToolButton>

QAction *MainWindow::addMenuAction(QMenu *menu, const QString &text, const QKeySequence &shortcut, void (MainWindow::*slot)()) {
    QAction *action = menu->addAction(text);
    action->setShortcut(shortcut);
    connect(action, &QAction::triggered, this, slot);
    return action;
}

void MainWindow::createMenuBar() {
    QMenu *file_menu = menuBar()->addMenu("File");
    addMenuAction(file_menu, "&New", QKeySequence::New, &MainWindow::newFile);
    addMenuAction(file_menu, "&Open...", QKeySequence::Open, &MainWindow::openFile);
    file_menu->addSeparator();
    save_action_ = addMenuAction(file_menu, "&Save", QKeySequence::Save, &MainWindow::saveFile);
    addMenuAction(file_menu, "Save &As...", QKeySequence::SaveAs, &MainWindow::saveFileAs);
    file_menu->addSeparator();
    addMenuAction(file_menu, "&Close", QKeySequence::Close, &MainWindow::closeFile);

    edit_menu_ = menuBar()->addMenu("Edit");
    undo_action_ = addMenuAction(edit_menu_, "&Undo", QKeySequence::Undo, &MainWindow::undo);
    redo_action_ = addMenuAction(edit_menu_, "&Redo", QKeySequence::Redo, &MainWindow::redo);
    edit_menu_->addSeparator();
    cut_action_ = addMenuAction(edit_menu_, "&Cut", QKeySequence::Cut, &MainWindow::cut);
    copy_action_ = addMenuAction(edit_menu_, "&Copy", QKeySequence::Copy, &MainWindow::copy);
    addMenuAction(edit_menu_, "&Paste", QKeySequence::Paste, &MainWindow::paste);
    delete_action_ = addMenuAction(edit_menu_, "&Delete", QKeySequence::Delete, &MainWindow::deleteSelected);
    edit_menu_->addSeparator();
    addMenuAction(edit_menu_, "Select &All", QKeySequence::SelectAll, &MainWindow::selectAll);
    edit_menu_->addSeparator();
    front_action_ = addMenuAction(edit_menu_, "Bring to &Front", QKeySequence("Ctrl+]"), &MainWindow::bringToFront);
    back_action_ = addMenuAction(edit_menu_, "Send to &Back", QKeySequence("Ctrl+["), &MainWindow::sendToBack);
    // These are also in the style bar, which has room for an icon and a short name.
    front_action_->setIconText("Front");
    front_action_->setToolTip("Bring to front");
    back_action_->setIconText("Back");
    back_action_->setToolTip("Send to back");
    for (auto *action : {front_action_, back_action_}) action->setIconVisibleInMenu(false);

    QMenu *view_menu = menuBar()->addMenu("View");
    QAction *zoom_in = addMenuAction(view_menu, "Zoom &In", QKeySequence::ZoomIn, &MainWindow::zoomIn);
    zoom_in->setShortcuts({QKeySequence(QKeySequence::ZoomIn), QKeySequence("Ctrl+=")});  // Plus without Shift
    addMenuAction(view_menu, "Zoom &Out", QKeySequence::ZoomOut, &MainWindow::zoomOut);
    addMenuAction(view_menu, "&Actual Size", QKeySequence("Ctrl+0"), &MainWindow::resetZoom);
    addMenuAction(view_menu, "&Fit Drawing", QKeySequence("Ctrl+9"), &MainWindow::fitDrawing);
}

void MainWindow::createZoomButtons() {
    zoom_button_ = createButton("100%", "Zoom to the actual size", &MainWindow::resetZoom);
    statusBar()->addPermanentWidget(createButton("\u2212", "Zoom out", &MainWindow::zoomOut));
    statusBar()->addPermanentWidget(zoom_button_);
    statusBar()->addPermanentWidget(createButton("+", "Zoom in", &MainWindow::zoomIn));
}

QToolButton *MainWindow::createButton(const QString &text, const QString &status_tip, void (MainWindow::*slot)()) {
    auto *button = new QToolButton(this);
    button->setText(text);
    button->setStatusTip(status_tip);
    button->setToolTip(status_tip);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setAutoRaise(true);
    connect(button, &QToolButton::clicked, this, slot);
    return button;
}

void MainWindow::connectSignals() {
    connect(canvas_, &Canvas::textEdited, this, &MainWindow::updateUIState);
    connect(canvas_, &Canvas::zoomChanged, this, [this] { zoom_button_->setText(QString::number(qRound(canvas_->zoom() * 100.0)) + "%"); });
    connect(canvas_, &Canvas::selectionChanged, this, &MainWindow::updateUIState);
    connect(canvas_, &Canvas::escapePressed, this, &MainWindow::handleEscape);
    connect(canvas_, &Canvas::toolFinished, this, &MainWindow::handleEscape);
    connect(canvas_, &Canvas::menuRequested, this, [this](const QPoint &pos) { edit_menu_->popup(pos); });
    connect(canvas_, &Canvas::deleteRequested, this, &MainWindow::deleteSelected);

    const QUndoStack *undo_stack = document_->undoStack();
    connect(undo_stack, &QUndoStack::cleanChanged, this, &MainWindow::updateUIState);
    connect(undo_stack, &QUndoStack::canUndoChanged, this, &MainWindow::updateUIState);
    connect(undo_stack, &QUndoStack::canRedoChanged, this, &MainWindow::updateUIState);
}

void MainWindow::showStatusAndUpdate(const QString &message) {
    statusBar()->showMessage(message, 2000);
    updateUIState();
}

void MainWindow::updateWindowTitle() {
    const QString name = document_->filePath().isEmpty() ? "Untitled" : QFileInfo(document_->filePath()).fileName();
    const QString suffix = isModified() ? " *" : "";
    setWindowTitle("SVG Editor - " + name + suffix);
}

void MainWindow::updateUIState() {
    updateWindowTitle();
    undo_action_->setEnabled(document_->undoStack()->canUndo());
    redo_action_->setEnabled(document_->undoStack()->canRedo());
    save_action_->setEnabled(isModified());
    const bool has_selection = canvas_->hasSelection();
    for (auto *action : {cut_action_, copy_action_, delete_action_, front_action_, back_action_}) action->setEnabled(has_selection);
    updateStyleBar();
}
