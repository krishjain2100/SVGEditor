#include "window/mainwindow.hpp"
#include <QFileDialog>
#include <QMessageBox>
#include <QPushButton>

void MainWindow::newFile() {
    if (!maybeSave()) return;
    document_->clear();
    canvas_->fitDrawing(1.0);
    showStatusAndUpdate("New file");
}

void MainWindow::openFile() {
    if (!maybeSave()) return;
    QString file_path = QFileDialog::getOpenFileName(
        this, "Open SVG File", "", "SVG Files (*.svg);;All Files (*)");
    if (!file_path.isEmpty()) {
        if (!document_->load(file_path)) {
            QMessageBox::warning(this, "Open Failed", document_->lastError());
            return;
        }
        canvas_->fitDrawing(1.0);
        showStatusAndUpdate("Opened: " + file_path);
        const QStringList unsupported = document_->unsupportedFeatures();
        if (!unsupported.isEmpty()) {
            QMessageBox::warning(this, "Unsupported Content",
                "This file uses features that are not supported. They are not shown and will be lost if you save over the file:\n\n"
                + unsupported.join(", "));
        }
    }
}

void MainWindow::saveFile() {
    if (document_->filePath().isEmpty()) saveFileAs();
    else performSave(document_->filePath());
}

void MainWindow::saveFileAs() {
    QFileDialog dialog(this, "Save SVG File", document_->filePath(), "SVG Files (*.svg);;All Files (*)");
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix("svg");
    if (dialog.exec() != QDialog::Accepted) return;
    performSave(dialog.selectedFiles().constFirst());
}

bool MainWindow::maybeSave() {
    //true: caller should continue the action
    //false: caller should abort (the user hit Cancel or a save failed)
    canvas_->finishEditing();
    if (!document_->isModified()) return true;
    const QMessageBox::StandardButton result = QMessageBox::question(
        this, "Unsaved Changes", "Save changes before closing?",
        QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel
    );

    if (result == QMessageBox::No) return true;
    if (result != QMessageBox::Yes) return false;
    saveFile();
    return !document_->isModified();
}

void MainWindow::performSave(const QString &path) {
    canvas_->finishEditing();
    if (document_->savingLosesContent(path)) {
        QMessageBox box(QMessageBox::Warning, "Unsupported Content",
            "Saving over this file will permanently remove the parts that the editor does not support:\n\n" + document_->unsupportedFeatures().join(", "),
            QMessageBox::Cancel, this);
        const auto *save_as = box.addButton("Save As...", QMessageBox::AcceptRole);
        const auto *overwrite = box.addButton("Overwrite", QMessageBox::DestructiveRole);
        box.exec();
        if (box.clickedButton() == save_as) saveFileAs();
        if (box.clickedButton() != overwrite) return;
    }
    if (!document_->save(path, canvas_->drawingBounds())) {
        QMessageBox::warning(this, "Save Failed", document_->lastError());
        return;
    }
    showStatusAndUpdate("Saved: " + path);
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (maybeSave()) event->accept();
    else event->ignore();
}
