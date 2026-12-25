#pragma once

#include "shapes/radialshape.hpp"

class Circle : public RadialShape {
public:
    using RadialShape::RadialShape;

    bool parseSvgElement(const SvgHelpers::Attributes &attributes, const std::string &text_value, const SvgHelpers::Viewport &viewport) override;
    ShapeKind getKind() const override { return ShapeKind::Circle; }
    bool canRotate() const override { return false; }
    std::shared_ptr<GraphicsObject> clone() const override { return std::make_shared<Circle>(*this); }

protected:
    const char *tagName() const override { return "circle"; }
    void writeGeometry(std::ostream &out) const override;
};
