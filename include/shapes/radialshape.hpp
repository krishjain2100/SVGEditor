#pragma once

#include "shapes/graphicsobject.hpp"

// A shape defined by its center and radius.
class RadialShape : public GraphicsObject {
public:
    RadialShape() = default;
    RadialShape(double cx, double cy, double r) : cx_(cx), cy_(cy), r_(r) {}

    void translate(double dx, double dy) override { cx_ += dx; cy_ += dy; }
    SvgHelpers::Point anchor() const override { return {cx_, cy_}; }

    double getCx() const { return cx_; }
    double getCy() const { return cy_; }
    double getR() const { return r_; }

    void setCx(double cx) { cx_ = cx; }
    void setCy(double cy) { cy_ = cy; }
    void setR(double r) { r_ = r; }

protected:
    double cx_ = 0.0;
    double cy_ = 0.0;
    double r_ = 0.0;
};
