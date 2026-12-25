#pragma once

#include <cmath>
#include <map>
#include <string>
#include <vector>

// Helpers for reading and writing SVG markup.
namespace SvgHelpers {
    struct Point {
        double x;
        double y;
    };

    // Size of the drawing area, which percentages refer to.
    struct Viewport {
        double width = 0.0;
        double height = 0.0;
        double diagonal() const { return std::sqrt((width * width + height * height) / 2.0); }  // Normalized as defined by SVG for radii and stroke widths
    };

    // Leading number of `value` (units are ignored), or `fallback` if there is none.
    // "50%" means half of `percent_base`.
    double parseLength(const std::string &value, double percent_base, double fallback);

    // The attributes of one tag.
    class Attributes {
    public:
        Attributes() = default;
        // `start_tag` is complete, e.g. <rect x="1" y="2"/>.
        explicit Attributes(const std::string &start_tag);

        // Decoded value, or "" when the attribute is missing.
        std::string get(const std::string &name) const { return find(values_, name); }
        // The same, but a declaration inside style="..." takes precedence.
        std::string style(const std::string &name) const;
        double length(const std::string &name, double percent_base, double fallback = 0.0) const {
            return parseLength(get(name), percent_base, fallback);
        }

    private:
        using Map = std::map<std::string, std::string>;
        static std::string find(const Map &map, const std::string &name);

        Map values_;
        Map style_;
    };

    // `point` turned clockwise around `center`.
    Point rotated(const Point &point, double degrees, const Point &center);
    // Reads a transform that is a single rotate(). False for anything else.
    bool parseRotation(const std::string &transform, double &degrees, Point &center);

    std::vector<double> parseNumberList(const std::string &value);
    std::vector<Point> parsePoints(const std::string &points);

    std::string escapeXml(const std::string &text);
    std::string unescapeXml(const std::string &text);
    // Trims and collapses whitespace the way SVG renders text content.
    std::string collapseWhitespace(const std::string &text);
}
