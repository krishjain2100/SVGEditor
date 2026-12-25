#include "shapes/textshape.hpp"

TextShape::TextShape(double x, double y, const std::string &text, double font_size)
    : x_(x), y_(y), text_(text), font_size_(font_size) {
    stroke_ = "none";
    fill_ = "black";
}

void TextShape::writeGeometry(std::ostream &out) const {
    writeAttribute(out, "x", x_);
    writeAttribute(out, "y", y_);
    writeAttribute(out, "font-size", font_size_);
    if (!font_family_.empty()) writeAttribute(out, "font-family", SvgHelpers::escapeXml(font_family_));
    if (!font_weight_.empty()) writeAttribute(out, "font-weight", SvgHelpers::escapeXml(font_weight_));
    if (!font_style_.empty()) writeAttribute(out, "font-style", SvgHelpers::escapeXml(font_style_));
}

bool TextShape::hasStyleOf(const GraphicsObject &other) const {
    const auto &text = static_cast<const TextShape &>(other);
    return GraphicsObject::hasStyleOf(other) && font_size_ == text.font_size_ && font_family_ == text.font_family_
        && font_weight_ == text.font_weight_ && font_style_ == text.font_style_;
}

void TextShape::translate(double dx, double dy) {
    x_ += dx;
    y_ += dy;
}

bool TextShape::parseSvgElement(const SvgHelpers::Attributes &attributes, const std::string &text_value, const SvgHelpers::Viewport &viewport) {
    x_ = attributes.length("x", viewport.width);
    y_ = attributes.length("y", viewport.height);
    font_size_ = SvgHelpers::parseLength(attributes.style("font-size"), kDefaultFontSize, kDefaultFontSize);
    font_family_ = attributes.style("font-family");
    font_weight_ = attributes.style("font-weight");
    font_style_ = attributes.style("font-style");
    text_ = SvgHelpers::unescapeXml(SvgHelpers::collapseWhitespace(text_value));
    parseStyle(attributes, viewport);
    return font_size_ > 0.0 && !text_.empty();
}
