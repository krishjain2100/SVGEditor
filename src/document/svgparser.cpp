#include "document/svgparser.hpp"
#include "shapes/circle.hpp"
#include "shapes/hexagon.hpp"
#include "shapes/line.hpp"
#include "shapes/polyline.hpp"
#include "shapes/rectangle.hpp"
#include "shapes/textshape.hpp"
#include <initializer_list>

namespace {
    const std::string::size_type npos = std::string::npos;

    // Index just past the '>' closing the tag at `pos`; a '>' inside quotes does not count.
    size_t findTagEnd(const std::string &content, size_t pos) {
        char quote = '\0';
        for (; pos < content.size(); ++pos) {
            const char ch = content[pos];
            if (quote != '\0') {
                if (ch == quote) quote = '\0';
            } else if (ch == '"' || ch == '\'') {
                quote = ch;
            } else if (ch == '>') {
                return pos + 1;
            }
        }
        return npos;
    }

    // Index just past `terminator`, or npos.
    size_t skipPast(const std::string &content, const std::string &terminator, size_t pos) {
        const size_t found = content.find(terminator, pos);
        return found == npos ? npos : found + terminator.size();
    }

    std::string stripTags(const std::string &text) {
        std::string out;
        size_t pos = 0;
        while (pos < text.size()) {
            const size_t tag = text.find('<', pos);
            out += text.substr(pos, tag == npos ? npos : tag - pos);
            if (tag == npos) break;
            pos = text.compare(tag, 4, "<!--") == 0 ? skipPast(text, "-->", tag) : findTagEnd(text, tag);
        }
        return out;
    }

    std::shared_ptr<GraphicsObject> createShape(const std::string &name) {
        if (name == "rect") return std::make_shared<Rectangle>();
        if (name == "circle") return std::make_shared<Circle>();
        if (name == "line") return std::make_shared<Line>();
        if (name == "polyline") return std::make_shared<Polyline>();
        if (name == "polygon") return std::make_shared<Hexagon>();
        if (name == "text") return std::make_shared<TextShape>();
        return nullptr;
    }

    bool isOneOf(const std::string &name, std::initializer_list<const char *> names) {
        for (const char *candidate : names) {
            if (name == candidate) return true;
        }
        return false;
    }
}

struct SVGParser::Tag {
    std::string name;            // Without the svg: prefix
    std::string qualified_name;  // As written in the file
    SvgHelpers::Attributes attributes;
    bool self_closing = false;
};

// Walks over the start tags of a document, skipping comments, CDATA,
// declarations and end tags.
class SVGParser::TagReader {
public:
    explicit TagReader(const std::string &content) : content_(content) {}

    // True if the document ended in the middle of some markup.
    bool isDamaged() const { return damaged_; }

    bool next(Tag &tag) {
        while (!damaged_ && (pos_ = content_.find('<', pos_)) != npos) {
            const size_t start = pos_;
            moveTo(findMarkupEnd(start));
            if (damaged_) return false;
            const char kind = content_[start + 1];
            if (kind == '!' || kind == '?' || kind == '/') continue;

            const std::string element = content_.substr(start, pos_ - start);
            tag.attributes = SvgHelpers::Attributes(element);
            tag.qualified_name = element.substr(1, element.find_first_of(" \t\r\n/>") - 1);
            tag.name = tag.qualified_name.compare(0, 4, "svg:") == 0 ? tag.qualified_name.substr(4) : tag.qualified_name;
            tag.self_closing = element[element.size() - 2] == '/';
            return true;
        }
        return false;
    }

    // Returns everything up to the end tag of `tag`, which next() has just read.
    std::string readContent(const Tag &tag) {
        if (tag.self_closing) return "";
        const size_t start = pos_;
        moveTo(content_.find("</" + tag.qualified_name, start));
        return damaged_ ? "" : content_.substr(start, pos_ - start);
    }

private:
    size_t findMarkupEnd(size_t start) const {
        if (content_.compare(start, 4, "<!--") == 0) return skipPast(content_, "-->", start);
        if (content_.compare(start, 9, "<![CDATA[") == 0) return skipPast(content_, "]]>", start);
        if (content_.compare(start, 2, "<?") == 0) return skipPast(content_, "?>", start);
        return findTagEnd(content_, start);
    }
    void moveTo(size_t pos) {
        damaged_ = pos == npos;
        pos_ = pos;
    }

    const std::string &content_;
    size_t pos_ = 0;
    bool damaged_ = false;
};

std::vector<std::shared_ptr<GraphicsObject>> SVGParser::parse(const std::string &content) {
    last_error_.clear();
    unsupported_.clear();
    view_box_ = ViewBox();

    std::vector<std::shared_ptr<GraphicsObject>> shapes;
    TagReader reader(content);
    Tag tag;
    bool in_svg = false;
    while (reader.next(tag)) {
        if (tag.name == "svg") {
            if (!in_svg) parseViewBox(tag.attributes);
            in_svg = true;
            noteUnsupportedAttributes(tag.attributes, true);
        } else if (in_svg) {
            if (const auto shape = parseTag(tag, reader)) shapes.push_back(shape);
        }
    }
    if (reader.isDamaged()) last_error_ = "The file is damaged or incomplete.";
    else if (!in_svg) last_error_ = "This is not an SVG file.";
    if (!last_error_.empty()) shapes.clear();
    return shapes;
}

std::shared_ptr<GraphicsObject> SVGParser::parseTag(const Tag &tag, TagReader &reader) {
    if (tag.name.find(':') != npos) return nullptr;  // Other namespaces, e.g. editor metadata
    if (isOneOf(tag.name, {"g", "a"})) {
        noteUnsupportedAttributes(tag.attributes, true);
        return nullptr;
    }
    if (isOneOf(tag.name, {"title", "desc", "metadata"})) {
        reader.readContent(tag);
        return nullptr;
    }
    if (isOneOf(tag.name, {"defs", "symbol", "clipPath", "mask", "pattern", "marker", "style", "script"})) {
        // The contents of these are not drawn where they appear.
        reader.readContent(tag);
        if (!tag.self_closing) unsupported_.insert("<" + tag.name + ">");
        return nullptr;
    }
    return parseShape(tag, reader);
}

std::shared_ptr<GraphicsObject> SVGParser::parseShape(const Tag &tag, TagReader &reader) {
    const auto shape = createShape(tag.name);
    if (!shape) {
        unsupported_.insert("<" + tag.name + ">");
        return nullptr;
    }
    std::string text_value;
    if (shape->getKind() == ShapeKind::Text) {
        text_value = reader.readContent(tag);
        if (text_value.find("<tspan") != npos) unsupported_.insert("<tspan>");
        text_value = stripTags(text_value);
    }
    if (!shape->parseSvgElement(tag.attributes, text_value, {view_box_.width, view_box_.height})) {
        if (shape->getKind() == ShapeKind::Hexagon) unsupported_.insert("<polygon> (other than regular hexagons)");
        return nullptr;
    }
    double degrees = 0.0;
    SvgHelpers::Point center{0.0, 0.0};
    const bool is_rotated = SvgHelpers::parseRotation(tag.attributes.style("transform"), degrees, center);
    if (is_rotated) shape->rotate(degrees, center);
    noteUnsupportedAttributes(tag.attributes, false, is_rotated);
    return shape;
}

void SVGParser::parseViewBox(const SvgHelpers::Attributes &attributes) {
    const std::vector<double> box = SvgHelpers::parseNumberList(attributes.get("viewBox"));
    if (box.size() == 4 && box[2] > 0.0 && box[3] > 0.0) {
        view_box_ = {box[0], box[1], box[2], box[3]};
        return;
    }
    const auto parseLength = [&attributes](const char *attr, double fallback) {
        const double length = attributes.length(attr, 0.0, fallback);  // Percentages depend on the page
        return length > 0.0 ? length : fallback;
    };
    view_box_.width = parseLength("width", view_box_.width);
    view_box_.height = parseLength("height", view_box_.height);
}

void SVGParser::noteUnsupportedAttributes(const SvgHelpers::Attributes &attributes, bool is_container, bool is_rotated) {
    if (!is_rotated && !attributes.style("transform").empty()) unsupported_.insert("transform");
    for (const char *attr : {"opacity", "fill-opacity", "stroke-opacity", "stroke-dasharray", "clip-path",
                             "mask", "filter", "class", "text-anchor"}) {
        if (!attributes.style(attr).empty()) unsupported_.insert(attr);
    }
    if (!is_container) return;
    for (const char *attr : {"fill", "stroke", "stroke-width", "font-size", "font-family", "font-weight", "font-style"}) {
        if (!attributes.style(attr).empty()) unsupported_.insert("group styles");
    }
}
