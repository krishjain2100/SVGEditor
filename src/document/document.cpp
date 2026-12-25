#include "document/document.hpp"
#include "document/svgparser.hpp"
#include "document/svgwriter.hpp"
#include <QFile>
#include <QSaveFile>
#include <QUndoCommand>
#include <algorithm>
#include <cmath>

namespace {
    constexpr double kPictureTolerance = 0.01;  // Hides rounding errors

    QRectF toRect(const SVGParser::ViewBox &box) { return QRectF(box.x, box.y, box.width, box.height); }
}

class Document::ChangeCommand : public QUndoCommand {
public:
    ChangeCommand(const QString &text, Document *document, const std::vector<Change> &changes, int merge_id)
        : QUndoCommand(text), document_(document), changes_(changes), merge_id_(merge_id) {}

    void redo() override {
        emit document_->changeStarted();
        for (const Change &change : changes_) document_->apply(change.index, change.before, change.after);
        emit document_->changeFinished();
    }
    void undo() override {
        emit document_->changeStarted();
        for (auto it = changes_.rbegin(); it != changes_.rend(); ++it) document_->apply(it->index, it->after, it->before);
        emit document_->changeFinished();
    }

    // Qt only merges commands with the same id. Only replacements have one.
    int id() const override { return merge_id_; }
    bool mergeWith(const QUndoCommand *other) override {
        for (const Change &later : static_cast<const ChangeCommand *>(other)->changes_) {
            const auto same = std::find_if(changes_.begin(), changes_.end(), [&](const Change &change) { return change.index == later.index; });
            if (same == changes_.end()) changes_.push_back(later);
            else same->after = later.after;
        }
        return true;
    }

private:
    Document *document_;
    std::vector<Change> changes_;
    int merge_id_;
};

Document::Document(QObject *parent) : QObject(parent), page_(toRect(SVGParser::ViewBox())) {}

Document::~Document() {
    // Listeners may already be partly destroyed.
    undo_stack_.blockSignals(true);
}

void Document::addShapes(const QString &text, const std::vector<ShapePtr> &shapes) {
    std::vector<Change> changes;
    for (const auto &shape : shapes) changes.push_back({shapes_.size() + changes.size(), nullptr, shape});
    push(text, changes);
}

void Document::removeShapes(const QString &text, const std::vector<size_t> &indexes) {
    // From the top down, so that the remaining indexes stay valid.
    std::vector<Change> changes;
    for (auto it = indexes.rbegin(); it != indexes.rend(); ++it) changes.push_back({*it, shapes_[*it], nullptr});
    push(text, changes);
}

size_t Document::restack(const QString &text, const std::vector<size_t> &indexes, bool to_front) {
    const size_t first = to_front ? shapes_.size() - indexes.size() : 0;
    if (indexes.empty() || (indexes.front() == first && indexes.back() == first + indexes.size() - 1)) return first;
    std::vector<Change> changes;
    for (auto it = indexes.rbegin(); it != indexes.rend(); ++it) changes.push_back({*it, shapes_[*it], nullptr});
    for (size_t i = 0; i < indexes.size(); ++i) changes.push_back({first + i, nullptr, shapes_[indexes[i]]});
    push(text, changes);
    return first;
}

void Document::replaceShapes(const QString &text, const std::map<size_t, ShapePtr> &shapes, int merge_id) {
    std::vector<Change> changes;
    for (const auto &[index, shape] : shapes) changes.push_back({index, shapes_[index], shape});
    push(text, changes, merge_id);
}

void Document::push(const QString &text, const std::vector<Change> &changes, int merge_id) {
    if (!changes.empty()) undo_stack_.push(new ChangeCommand(text, this, changes, merge_id));  // The stack takes ownership
}

void Document::apply(size_t index, const ShapePtr &before, const ShapePtr &after) {
    const auto position = shapes_.begin() + static_cast<std::ptrdiff_t>(index);
    if (!before) {
        shapes_.insert(position, after);
        emit shapeInserted(index);
    } else if (!after) {
        shapes_.erase(position);
        emit shapeRemoved(index);
    } else {
        *position = after;
        emit shapeReplaced(index);
    }
}

void Document::copy(const std::vector<size_t> &indexes) {
    if (indexes.empty()) return;
    clipboard_.clear();
    for (const size_t index : indexes) clipboard_.push_back(shapes_[index]);
}

void Document::paste(const QPointF &offset) {
    for (auto &shape : clipboard_) {
        const auto moved = shape->clone();
        moved->translate(offset.x(), offset.y());
        shape = moved;
    }
    addShapes("Paste", clipboard_);
}

void Document::clear() { replaceContent("", toRect(SVGParser::ViewBox()), {}, {}); }

void Document::replaceContent(const QString &path, const QRectF &page, const std::vector<ShapePtr> &shapes, const QStringList &unsupported) {
    file_path_ = path;
    page_ = page;
    shapes_ = shapes;
    unsupported_features_ = unsupported;
    last_error_.clear();
    emit contentReplaced();
    undo_stack_.clear();
}

bool Document::load(const QString &path) {
    QFile file(path);
    const QByteArray content = file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    if (file.error() != QFileDevice::NoError) {
        last_error_ = "Could not open " + path + ": " + file.errorString();
        return false;
    }
    SVGParser parser;
    const auto shapes = parser.parse(content.toStdString());
    if (!parser.getLastError().empty()) {
        last_error_ = QString::fromStdString(parser.getLastError());
        return false;
    }
    QStringList unsupported;
    for (const auto &name : parser.getUnsupported()) unsupported.append(QString::fromStdString(name));
    replaceContent(path, toRect(parser.getViewBox()), {shapes.begin(), shapes.end()}, unsupported);
    return true;
}

QRectF Document::pictureRect(const QRectF &content) const {
    const auto down = [](double value) { return std::floor(value + kPictureTolerance); };
    const auto up = [](double value) { return std::ceil(value - kPictureTolerance); };
    QRectF picture = page_;
    if (content.isNull()) return picture;
    if (content.left() < picture.left() - kPictureTolerance) picture.setLeft(down(content.left()));
    if (content.top() < picture.top() - kPictureTolerance) picture.setTop(down(content.top()));
    if (content.right() > picture.right() + kPictureTolerance) picture.setRight(up(content.right()));
    if (content.bottom() > picture.bottom() + kPictureTolerance) picture.setBottom(up(content.bottom()));
    return picture;
}

bool Document::save(const QString &path, const QRectF &content) {
    const QRectF picture = pictureRect(content);
    const std::string svg = SVGWriter::write(shapes_, picture.x(), picture.y(), picture.width(), picture.height());

    // QSaveFile writes to a temporary file and only replaces the target in commit(),
    // so a failed save leaves the previous version intact.
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)
        || file.write(svg.data(), static_cast<qint64>(svg.size())) != static_cast<qint64>(svg.size())
        || !file.commit()) {
        last_error_ = "Could not save " + path + ": " + file.errorString();
        return false;
    }
    file_path_ = path;
    unsupported_features_.clear();  // The saved file does not contain them
    last_error_.clear();
    undo_stack_.setClean();
    return true;
}
