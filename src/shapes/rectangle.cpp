#include "shapes/rectangle.hpp"
#include <algorithm>

void Rectangle::writeGeometry(std::ostream &out) const {
    writeAttribute(out, "x", x_);
    writeAttribute(out, "y", y_);
    writeAttribute(out, "width", width_);
    writeAttribute(out, "height", height_);
    if (rx_ > 0.0) writeAttribute(out, "rx", rx_);
    if (ry_ > 0.0) writeAttribute(out, "ry", ry_);
}

void Rectangle::translate(double dx, double dy) {
    x_ += dx;
    y_ += dy;
}

bool Rectangle::parseSvgElement(const SvgHelpers::Attributes &attributes, const std::string &, const SvgHelpers::Viewport &viewport) {
    x_ = attributes.length("x", viewport.width);
    y_ = attributes.length("y", viewport.height);
    width_ = attributes.length("width", viewport.width);
    height_ = attributes.length("height", viewport.height);
    // A corner radius given for only one axis applies to both.
    const double rx = attributes.length("rx", viewport.width, -1.0);
    const double ry = attributes.length("ry", viewport.height, -1.0);
    rx_ = std::max(0.0, rx < 0.0 ? ry : rx);
    ry_ = std::max(0.0, ry < 0.0 ? rx : ry);
    parseStyle(attributes, viewport);
    return width_ > 0.0 && height_ > 0.0;
}
