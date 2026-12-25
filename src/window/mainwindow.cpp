#include <QStatusBar>
#include "window/mainwindow.hpp"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent) {
    setWindowTitle("SVG Editor");
    resize(1100, 800);
    
    document_ = new Document(this);
    canvas_ = new Canvas(document_, this);
    setCentralWidget(canvas_);
    
    canvas_->setCurrentTool(Canvas::Tool::Select);
    
    createMenuBar();
    createStyleBar();
    createToolBar();
    createZoomButtons();
    connectSignals();
    
    statusBar()->showMessage("Ready");
    updateUIState();
}

MainWindow::~MainWindow() {
    // Qt would delete the document first, but the canvas still uses it.
    delete canvas_;
}
