#include "shapes/polyline.hpp"
#include <algorithm>

void Polyline::translate(double dx, double dy) {
    for (auto &pt : points_) {
        pt.x += dx;
        pt.y += dy;
    }
}

SvgHelpers::Point Polyline::anchor() const {
    if (points_.empty()) return {0.0, 0.0};
    const auto x = std::minmax_element(points_.begin(), points_.end(), [](const Point &a, const Point &b) { return a.x < b.x; });
    const auto y = std::minmax_element(points_.begin(), points_.end(), [](const Point &a, const Point &b) { return a.y < b.y; });
    return {(x.first->x + x.second->x) / 2.0, (y.first->y + y.second->y) / 2.0};
}

bool Polyline::parseSvgElement(const SvgHelpers::Attributes &attributes, const std::string &, const SvgHelpers::Viewport &viewport) {
    points_ = SvgHelpers::parsePoints(attributes.get("points"));
    parseStyle(attributes, viewport);
    return points_.size() >= 2;
}
