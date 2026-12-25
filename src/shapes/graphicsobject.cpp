#include "shapes/graphicsobject.hpp"
#include <algorithm>
#include <sstream>

void GraphicsObject::parseStyle(const SvgHelpers::Attributes &attributes, const SvgHelpers::Viewport &viewport) {
    const std::string stroke = attributes.style("stroke");
    const std::string fill = attributes.style("fill");
    stroke_ = stroke.empty() ? "none" : stroke;
    fill_ = fill.empty() ? "black" : fill;
    stroke_width_ = std::max(0.0, SvgHelpers::parseLength(attributes.style("stroke-width"), viewport.diagonal(), 1.0));
}

void GraphicsObject::rotate(double degrees, const SvgHelpers::Point &center) {
    const SvgHelpers::Point before = anchor();
    // The editor writes the anchor as the center. It is rounded in the file, and must not move
    // the shape a little every time that the file is opened.
    constexpr double kSamePoint = 1e-6;
    if (std::hypot(before.x - center.x, before.y - center.y) > kSamePoint) {
        const SvgHelpers::Point after = SvgHelpers::rotated(before, degrees, center);
        translate(after.x - before.x, after.y - before.y);
    }
    if (canRotate()) setAngle(angle_ + degrees);
}

std::string GraphicsObject::toSVG() const {
    std::ostringstream out;
    out.precision(kSvgPrecision);
    out << "<" << tagName() << " ";
    writeGeometry(out);
    writeAttribute(out, "stroke", SvgHelpers::escapeXml(stroke_));
    writeAttribute(out, "stroke-width", stroke_width_);
    writeAttribute(out, "fill", SvgHelpers::escapeXml(fill_));
    if (angle_ != 0.0) out << "transform=\"rotate(" << angle_ << " " << anchor().x << " " << anchor().y << ")\" ";
    const std::string text = textContent();
    if (text.empty()) out << "/>";
    else out << ">" << SvgHelpers::escapeXml(text) << "</" << tagName() << ">";
    return out.str();
}

void GraphicsObject::writePoints(std::ostream &out, const std::vector<SvgHelpers::Point> &points) {
    out << "points=\"";
    for (size_t i = 0; i < points.size(); ++i) out << (i > 0 ? " " : "") << points[i].x << "," << points[i].y;
    out << "\" ";
}
