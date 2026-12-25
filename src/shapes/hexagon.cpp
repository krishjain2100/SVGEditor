#include "shapes/hexagon.hpp"
#include <algorithm>
#include <cmath>

std::vector<SvgHelpers::Point> Hexagon::corners(double cx, double cy, double r) {
    const double step = std::acos(-1.0) / 3.0;
    std::vector<SvgHelpers::Point> result;
    for (int i = 0; i < 6; ++i) result.push_back({cx + r * std::cos(step * i), cy + r * std::sin(step * i)});
    return result;
}

bool Hexagon::parseSvgElement(const SvgHelpers::Attributes &attributes, const std::string &, const SvgHelpers::Viewport &viewport) {
    const auto points = SvgHelpers::parsePoints(attributes.get("points"));
    if (points.size() != 6) return false;

    cx_ = 0.0;
    cy_ = 0.0;
    for (const auto &pt : points) {
        cx_ += pt.x / 6.0;
        cy_ += pt.y / 6.0;
    }
    r_ = std::hypot(points[0].x - cx_, points[0].y - cy_);
    if (r_ <= 0.0) return false;

    // This class only represents regular, unrotated hexagons. Accept the polygon
    // only if every corner of such a hexagon is present, whatever the point order.
    const double tolerance = 0.01 + r_ * 0.001;
    for (const auto &corner : corners(cx_, cy_, r_)) {
        const bool found = std::any_of(points.begin(), points.end(), [&](const auto &pt) {
            return std::hypot(pt.x - corner.x, pt.y - corner.y) <= tolerance;
        });
        if (!found) return false;
    }
    parseStyle(attributes, viewport);
    return true;
}
