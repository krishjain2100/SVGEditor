#pragma once

#include "shapes/radialshape.hpp"

class Hexagon : public RadialShape {
public:
    using RadialShape::RadialShape;

    bool parseSvgElement(const SvgHelpers::Attributes &attributes, const std::string &text_value, const SvgHelpers::Viewport &viewport) override;
    ShapeKind getKind() const override { return ShapeKind::Hexagon; }
    std::shared_ptr<GraphicsObject> clone() const override { return std::make_shared<Hexagon>(*this); }

    // Corners of a regular hexagon, starting at the rightmost one.
    static std::vector<SvgHelpers::Point> corners(double cx, double cy, double r);

protected:
    const char *tagName() const override { return "polygon"; }
    void writeGeometry(std::ostream &out) const override { writePoints(out, corners(cx_, cy_, r_)); }
};
