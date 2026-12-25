#pragma once

#include "shapes/graphicsobject.hpp"

class Line : public GraphicsObject {
public:
    Line() = default;
    Line(double x1, double y1, double x2, double y2) : x1_(x1), y1_(y1), x2_(x2), y2_(y2) {}

    bool parseSvgElement(const SvgHelpers::Attributes &attributes, const std::string &text_value, const SvgHelpers::Viewport &viewport) override;

    ShapeKind getKind() const override { return ShapeKind::Line; }
    bool canFill() const override { return false; }
    std::shared_ptr<GraphicsObject> clone() const override { return std::make_shared<Line>(*this); }
    void translate(double dx, double dy) override;
    void rotate(double degrees, const SvgHelpers::Point &center) override;
    bool canRotate() const override { return false; }
    SvgHelpers::Point anchor() const override { return {x1_, y1_}; }

    double getX1() const { return x1_; }
    double getY1() const { return y1_; }
    double getX2() const { return x2_; }
    double getY2() const { return y2_; }

    void setX1(double x1) { x1_ = x1; }
    void setY1(double y1) { y1_ = y1; }
    void setX2(double x2) { x2_ = x2; }
    void setY2(double y2) { y2_ = y2; }

protected:
    const char *tagName() const override { return "line"; }
    void writeGeometry(std::ostream &out) const override;

private:
    double x1_ = 0.0;
    double y1_ = 0.0;
    double x2_ = 0.0;
    double y2_ = 0.0;
};
