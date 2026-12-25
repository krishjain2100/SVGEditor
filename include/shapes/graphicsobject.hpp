#pragma once

#include "shapes/svg_helpers.hpp"
#include <cmath>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

enum class ShapeKind { Rectangle, Circle, Line, Polyline, Hexagon, Text };

class GraphicsObject {
public:
    virtual ~GraphicsObject() = default;
    std::string toSVG() const;
    virtual ShapeKind getKind() const = 0;
    // Whether the editor lets the user change the fill or stroke color.
    virtual bool canFill() const { return true; }
    virtual bool canStroke() const { return true; }
    virtual bool hasFont() const { return false; }
    // Text is drawn by its fill alone and would disappear without it.
    bool canRemoveFill() const { return canFill() && canStroke(); }
    // `other` has to be of the same kind.
    virtual bool hasStyleOf(const GraphicsObject &other) const {
        return stroke_ == other.stroke_ && stroke_width_ == other.stroke_width_ && fill_ == other.fill_;
    }
    virtual std::shared_ptr<GraphicsObject> clone() const = 0;
    virtual void translate(double dx, double dy) = 0;
    // Turns the shape clockwise around `center`.
    virtual void rotate(double degrees, const SvgHelpers::Point &center);
    // Whether the shape has an angle. A circle looks the same at any angle, and a line has its ends.
    virtual bool canRotate() const { return true; }
    // The point that getAngle() turns the shape around. The position and size are those before turning.
    virtual SvgHelpers::Point anchor() const = 0;
    // Reads the shape from the attributes of its tag. Percentages are relative to `viewport`.
    // Returns false if it cannot be represented.
    virtual bool parseSvgElement(const SvgHelpers::Attributes &attributes, const std::string &text_value, const SvgHelpers::Viewport &viewport) = 0;
    
    std::string getStroke() const { return stroke_; }
    double getStrokeWidth() const { return stroke_width_; }
    std::string getFill() const { return fill_; }
    double getAngle() const { return angle_; }  // Clockwise, in degrees from -180 to 180
    
    void setStroke(const std::string& stroke) { stroke_ = stroke; }
    void setStrokeWidth(double width) { stroke_width_ = width; }
    void setFill(const std::string& fill) { fill_ = fill; }
    void setAngle(double degrees) { angle_ = std::remainder(degrees, 360.0); }

protected:
    GraphicsObject() = default;
    GraphicsObject(const GraphicsObject &) = default;
    GraphicsObject &operator=(const GraphicsObject &) = default;

    // The parts of toSVG() that differ between shapes.
    virtual const char *tagName() const = 0;
    virtual void writeGeometry(std::ostream &out) const = 0;
    virtual std::string textContent() const { return ""; }

    template <class T>
    static void writeAttribute(std::ostream &out, const char *name, const T &value) { out << name << "=\"" << value << "\" "; }
    static void writePoints(std::ostream &out, const std::vector<SvgHelpers::Point> &points);

    // Reads the stroke and fill attributes. Missing ones take the defaults from
    // the SVG specification (black fill, no stroke).
    void parseStyle(const SvgHelpers::Attributes &attributes, const SvgHelpers::Viewport &viewport);
    
    std::string stroke_ = "black";  // Stroke (border) color
    double stroke_width_ = 1.0;     // Stroke width
    std::string fill_ = "none";     // Fill (interior) color

private:
    double angle_ = 0.0;
};

// A finished shape. To change it, change a clone() and replace it.
using ShapePtr = std::shared_ptr<const GraphicsObject>;

// Digits written for coordinates: the stream default of 6 loses precision.
constexpr int kSvgPrecision = 10;
