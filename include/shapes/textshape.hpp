#pragma once

#include "shapes/graphicsobject.hpp"

class TextShape : public GraphicsObject {
public:
    static constexpr double kDefaultFontSize = 16.0;

    TextShape() : TextShape(0.0, 0.0, "", 0.0) {}
    TextShape(double x, double y, const std::string &text, double font_size);

    bool parseSvgElement(const SvgHelpers::Attributes &attributes, const std::string &text_value, const SvgHelpers::Viewport &viewport) override;

    ShapeKind getKind() const override { return ShapeKind::Text; }
    bool canStroke() const override { return false; }
    bool hasFont() const override { return true; }
    bool hasStyleOf(const GraphicsObject &other) const override;
    std::shared_ptr<GraphicsObject> clone() const override { return std::make_shared<TextShape>(*this); }
    void translate(double dx, double dy) override;
    SvgHelpers::Point anchor() const override { return {x_, y_}; }

    double getX() const { return x_; }
    double getY() const { return y_; }
    const std::string &getText() const { return text_; }
    double getFontSize() const { return font_size_; }
    // As written in SVG, empty if not specified: a list of names, "bold" or "700", "italic".
    const std::string &getFontFamily() const { return font_family_; }
    const std::string &getFontWeight() const { return font_weight_; }
    const std::string &getFontStyle() const { return font_style_; }

    void setX(double x) { x_ = x; }
    void setY(double y) { y_ = y; }
    void setText(const std::string &text) { text_ = text; }
    void setFontSize(double size) { font_size_ = size; }
    void setFontFamily(const std::string &family) { font_family_ = family; }
    void setFontWeight(const std::string &weight) { font_weight_ = weight; }
    void setFontStyle(const std::string &style) { font_style_ = style; }

protected:
    const char *tagName() const override { return "text"; }
    void writeGeometry(std::ostream &out) const override;
    std::string textContent() const override { return text_; }

private:
    double x_ = 0.0;
    double y_ = 0.0;  // Baseline, as in SVG (not the top of the text)
    std::string text_;
    double font_size_ = 0.0;
    std::string font_family_;
    std::string font_weight_;
    std::string font_style_;
};
