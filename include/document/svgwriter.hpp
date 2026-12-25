#pragma once

#include <memory>
#include <string>
#include <vector>

class GraphicsObject;

class SVGWriter {
public:
    // Returns the complete SVG document.
    static std::string write(const std::vector<std::shared_ptr<const GraphicsObject>> &shapes,
                             double x, double y, double width, double height);
};
