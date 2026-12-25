#pragma once

#include <QMainWindow>
#include <QAction>
#include <QKeySequence>
#include <QList>
#include <QString>
#include <QCloseEvent>
#include <limits>

#include "document/document.hpp"
#include "canvas/canvas.hpp"

class QActionGroup;
class QDoubleSpinBox;
class QLineEdit;
class QMenu;
class QPushButton;
class QSlider;
class QToolButton;

class MainWindow : public QMainWindow {
    Q_OBJECT // for Qt's signal/slot mechanism

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void newFile();
    void openFile();
    void saveFile();
    void saveFileAs();
    void closeFile() { close(); }
    
    void undo() { canvas_->finishEditing(); document_->undoStack()->undo(); showStatusAndUpdate("Undo"); }
    void redo() { canvas_->finishEditing(); document_->undoStack()->redo(); showStatusAndUpdate("Redo"); }
    void cut() { canvas_->cutSelection(); showStatusAndUpdate("Cut"); }
    void copy() { canvas_->copySelection(); showStatusAndUpdate("Copy"); }
    void paste() { canvas_->pasteClipboard(); showStatusAndUpdate("Paste"); }
    void deleteSelected() { canvas_->deleteSelection(); showStatusAndUpdate("Delete"); }
    void selectAll() { canvas_->selectAll(); }
    void bringToFront() { canvas_->bringToFront(); showStatusAndUpdate("Brought to front"); }
    void sendToBack() { canvas_->sendToBack(); showStatusAndUpdate("Sent to back"); }

    void zoomIn() { canvas_->zoomIn(); }
    void zoomOut() { canvas_->zoomOut(); }
    void resetZoom() { canvas_->setZoom(1.0); }
    void fitDrawing() { canvas_->fitDrawing(std::numeric_limits<double>::infinity()); }

    void pickFillColor() { pickColor("Fill", canvas_->selectionFillColor(), Qt::white, &Canvas::setSelectionFillColor); }
    void removeFill() { canvas_->removeSelectionFill(); showStatusAndUpdate("Fill removed"); }
    void pickStrokeColor() { pickColor("Stroke", canvas_->selectionStrokeColor(), Qt::black, &Canvas::setSelectionStrokeColor); }

    void decreaseFontSize();
    void increaseFontSize();

    void handleEscape();

protected:
    void closeEvent(QCloseEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    // The Mac style has no highlight under the mouse and hardly shows what is checked.
    static constexpr const char *kFlatButtons = "QToolButton { border: none; border-radius: 4px; padding: 4px; }"
                                                "QToolButton:hover { background: rgba(128, 128, 128, 50); }"
                                                "QToolButton:checked { background: rgba(26, 115, 232, 100); }";

    void createMenuBar();
    void createToolBar();
    void createStyleBar();
    QWidget *createHistoryButtons();
    void createStrokeWidthButton();
    void createFontControls();
    QAction *addFont(const QString &family);
    void showFont(const QFont &font);
    void updateStyleBar();
    void createZoomButtons();
    void updateToolIcons();
    void connectSignals();
    void updateUIState();
    void updateWindowTitle();
    bool maybeSave();
    // Includes text that is still being typed.
    bool isModified() const { return document_->isModified() || canvas_->hasUncommittedText(); }
    QAction *addMenuAction(QMenu *menu, const QString &text, const QKeySequence &shortcut, void (MainWindow::*slot)());
    QToolButton *createButton(const QString &text, const QString &status_tip, void (MainWindow::*slot)());
    QAction *addTool(Canvas::Tool tool, const QString &label, const QString &key, const QString &status_tip);
    void setActiveTool(Canvas::Tool tool);
    void showStatusAndUpdate(const QString &message);
    // Asks first if this would remove unsupported content from the opened file.
    void performSave(const QString &path);
    // Starts at `current`, or at `fallback` if that is invalid.
    void pickColor(const QString &name, const QColor &current, const QColor &fallback, void (Canvas::*apply)(const QColor &));

    Document *document_ = nullptr;
    Canvas *canvas_ = nullptr;
    QActionGroup *tools_ = nullptr;  // One action per tool, which is its data()
    QAction *select_action_ = nullptr;
    QWidget *history_buttons_ = nullptr;  // In the corner, above the tools
    QToolButton *fill_button_ = nullptr;
    QToolButton *no_fill_button_ = nullptr;
    QToolButton *stroke_button_ = nullptr;
    QToolButton *stroke_width_button_ = nullptr;
    QSlider *stroke_width_slider_ = nullptr;
    QDoubleSpinBox *stroke_width_box_ = nullptr;
    int slider_drag_ = 0;  // Number of the current or last drag
    QPushButton *font_button_ = nullptr;
    QActionGroup *fonts_ = nullptr;  // One action per font in the menu of the button
    QWidget *font_size_controls_ = nullptr;
    QLineEdit *font_size_edit_ = nullptr;
    QAction *bold_action_ = nullptr;
    QAction *italic_action_ = nullptr;
    QList<QAction *> stroke_controls_;  // Hidden when they do not apply
    QList<QAction *> font_controls_;
    QToolButton *zoom_button_ = nullptr;

    // Actions that are enabled and disabled as the document changes
    QAction *save_action_ = nullptr;
    QAction *undo_action_ = nullptr;
    QAction *redo_action_ = nullptr;
    QAction *cut_action_ = nullptr;
    QAction *copy_action_ = nullptr;
    QAction *delete_action_ = nullptr;
    QAction *front_action_ = nullptr;
    QAction *back_action_ = nullptr;
    QMenu *edit_menu_ = nullptr;  // Also opened by a right click on the canvas
};
