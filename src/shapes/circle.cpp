#include "shapes/circle.hpp"

void Circle::writeGeometry(std::ostream &out) const {
    writeAttribute(out, "cx", cx_);
    writeAttribute(out, "cy", cy_);
    writeAttribute(out, "r", r_);
}

bool Circle::parseSvgElement(const SvgHelpers::Attributes &attributes, const std::string &, const SvgHelpers::Viewport &viewport) {
    cx_ = attributes.length("cx", viewport.width);
    cy_ = attributes.length("cy", viewport.height);
    r_ = attributes.length("r", viewport.diagonal());
    parseStyle(attributes, viewport);
    return r_ > 0.0;
}
