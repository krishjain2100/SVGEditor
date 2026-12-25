#pragma once

#include "shapes/svg_helpers.hpp"
#include <memory>
#include <set>
#include <string>
#include <vector>

class GraphicsObject;

class SVGParser {
public:
    struct ViewBox {
        double x = 0.0;
        double y = 0.0;
        double width = 800.0;
        double height = 600.0;
    };

    // Parses the text of an SVG file. Shapes are returned in document (i.e. stacking)
    // order. On failure the result is empty and getLastError() is set.
    std::vector<std::shared_ptr<GraphicsObject>> parse(const std::string &content);
    const std::string &getLastError() const { return last_error_; }
    const ViewBox &getViewBox() const { return view_box_; }
    // Names of elements and attributes in the file that the editor cannot represent.
    const std::set<std::string> &getUnsupported() const { return unsupported_; }

private:
    class TagReader;
    struct Tag;

    // Returns the shape drawn by `tag`, or null after noting what is unsupported.
    std::shared_ptr<GraphicsObject> parseTag(const Tag &tag, TagReader &reader);
    std::shared_ptr<GraphicsObject> parseShape(const Tag &tag, TagReader &reader);
    void parseViewBox(const SvgHelpers::Attributes &attributes);
    // `is_rotated` if the transform of the tag has been read.
    void noteUnsupportedAttributes(const SvgHelpers::Attributes &attributes, bool is_container, bool is_rotated = false);

    std::string last_error_;
    ViewBox view_box_;
    std::set<std::string> unsupported_;
};
