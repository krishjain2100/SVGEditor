#include "shapes/line.hpp"

void Line::writeGeometry(std::ostream &out) const {
    writeAttribute(out, "x1", x1_);
    writeAttribute(out, "y1", y1_);
    writeAttribute(out, "x2", x2_);
    writeAttribute(out, "y2", y2_);
}

void Line::translate(double dx, double dy) {
    x1_ += dx;
    y1_ += dy;
    x2_ += dx;
    y2_ += dy;
}

void Line::rotate(double degrees, const SvgHelpers::Point &center) {
    const SvgHelpers::Point first = SvgHelpers::rotated({x1_, y1_}, degrees, center);
    const SvgHelpers::Point second = SvgHelpers::rotated({x2_, y2_}, degrees, center);
    x1_ = first.x;
    y1_ = first.y;
    x2_ = second.x;
    y2_ = second.y;
}

bool Line::parseSvgElement(const SvgHelpers::Attributes &attributes, const std::string &, const SvgHelpers::Viewport &viewport) {
    x1_ = attributes.length("x1", viewport.width);
    y1_ = attributes.length("y1", viewport.height);
    x2_ = attributes.length("x2", viewport.width);
    y2_ = attributes.length("y2", viewport.height);
    parseStyle(attributes, viewport);
    fill_ = "none";
    return true;
}
