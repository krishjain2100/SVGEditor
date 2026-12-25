#pragma once

#include "shapes/graphicsobject.hpp"

class Polyline : public GraphicsObject {
public:
    using Point = SvgHelpers::Point;

    Polyline() = default;
    explicit Polyline(const std::vector<Point> &points) : points_(points) {}

    bool parseSvgElement(const SvgHelpers::Attributes &attributes, const std::string &text_value, const SvgHelpers::Viewport &viewport) override;

    ShapeKind getKind() const override { return ShapeKind::Polyline; }
    bool canFill() const override { return false; }
    std::shared_ptr<GraphicsObject> clone() const override { return std::make_shared<Polyline>(*this); }
    void translate(double dx, double dy) override;
    SvgHelpers::Point anchor() const override;  // The center of the box around the points

    const std::vector<Point> &getPoints() const { return points_; }
    void setPoints(const std::vector<Point> &points) { points_ = points; }

protected:
    const char *tagName() const override { return "polyline"; }
    void writeGeometry(std::ostream &out) const override { writePoints(out, points_); }

private:
    std::vector<Point> points_;
};
