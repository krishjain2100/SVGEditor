#pragma once

#include "shapes/graphicsobject.hpp"
#include <QFileInfo>
#include <QObject>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QUndoStack>
#include <map>
#include <vector>

// A drawing: its shapes, undo history, file and clipboard. It does not know how it is
// displayed; views follow its signals. Shapes are never modified in place: every change
// puts a new shape in the place of the old one and goes through the undo stack.
class Document : public QObject {
    Q_OBJECT

public:
    static constexpr int kNoMerge = -1;

    explicit Document(QObject *parent = nullptr);
    ~Document() override;

    const std::vector<ShapePtr> &shapes() const { return shapes_; }  // In stacking order
    // The area that the opened file shows, or that of a new document.
    QRectF page() const { return page_; }
    // The page, made larger where necessary to show `content` as well.
    QRectF pictureRect(const QRectF &content) const;
    QUndoStack *undoStack() { return &undo_stack_; }
    bool isModified() const { return !undo_stack_.isClean(); }

    // Each of these is one undo step called `text`, or nothing if there is nothing to change.
    void addShapes(const QString &text, const std::vector<ShapePtr> &shapes);
    void removeShapes(const QString &text, const std::vector<size_t> &indexes);  // Ascending
    // Successive calls with the same `merge_id` become one undo step, e.g. while dragging a slider.
    void replaceShapes(const QString &text, const std::map<size_t, ShapePtr> &shapes, int merge_id = kNoMerge);

    // Moves shapes (ascending) in front of or behind all others, keeping their own order.
    // Returns the new index of the first one.
    size_t restack(const QString &text, const std::vector<size_t> &indexes, bool to_front);

    void copy(const std::vector<size_t> &indexes);
    const std::vector<ShapePtr> &clipboard() const { return clipboard_; }
    // Moves the clipboard by `offset` first, so that repeated pastes cascade.
    void paste(const QPointF &offset);

    void clear();
    // On failure these return false, set lastError() and leave everything as it was.
    bool load(const QString &path);
    // `content` is the area the shapes cover: all of it will be visible in the file.
    bool save(const QString &path, const QRectF &content);
    QString lastError() const { return last_error_; }
    QString filePath() const { return file_path_; }  // Empty for a new document
    // What the file contains that the editor had to leave out.
    QStringList unsupportedFeatures() const { return unsupported_features_; }
    // Whether saving to `path` would remove those features from the opened file.
    bool savingLosesContent(const QString &path) const { return !unsupported_features_.isEmpty() && QFileInfo(path) == QFileInfo(file_path_); }

signals:
    // Around the signals of one undo step, which can be many.
    void changeStarted();
    void changeFinished();
    void shapeInserted(size_t index);
    void shapeRemoved(size_t index);
    void shapeReplaced(size_t index);
    void contentReplaced();

private:
    struct Change {
        size_t index;
        ShapePtr before;  // Null for a new shape
        ShapePtr after;   // Null for a removed shape
    };
    class ChangeCommand;

    void push(const QString &text, const std::vector<Change> &changes, int merge_id = kNoMerge);
    void apply(size_t index, const ShapePtr &before, const ShapePtr &after);
    void replaceContent(const QString &path, const QRectF &page, const std::vector<ShapePtr> &shapes, const QStringList &unsupported);

    std::vector<ShapePtr> shapes_;
    QRectF page_;
    QUndoStack undo_stack_;
    std::vector<ShapePtr> clipboard_;
    QString file_path_;
    QString last_error_;
    QStringList unsupported_features_;
};
