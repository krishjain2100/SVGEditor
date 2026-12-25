#pragma once

#include "shapes/graphicsobject.hpp"

class Rectangle : public GraphicsObject {
public:
    Rectangle() = default;
    Rectangle(double x, double y, double width, double height, double corner_radius = 0.0)
        : x_(x), y_(y), width_(width), height_(height), rx_(corner_radius), ry_(corner_radius) {}

    bool parseSvgElement(const SvgHelpers::Attributes &attributes, const std::string &text_value, const SvgHelpers::Viewport &viewport) override;
    
    ShapeKind getKind() const override { return ShapeKind::Rectangle; }
    std::shared_ptr<GraphicsObject> clone() const override { return std::make_shared<Rectangle>(*this); }
    void translate(double dx, double dy) override;
    SvgHelpers::Point anchor() const override { return {x_ + width_ / 2.0, y_ + height_ / 2.0}; }
    
    double getX() const { return x_; }
    double getY() const { return y_; }
    double getWidth() const { return width_; }
    double getHeight() const { return height_; }
    double getRx() const { return rx_; }
    double getRy() const { return ry_; }
    
    void setX(double x) { x_ = x; }
    void setY(double y) { y_ = y; }
    void setWidth(double width) { width_ = width; }
    void setHeight(double height) { height_ = height; }
    void setRx(double rx) { rx_ = rx; }
    void setRy(double ry) { ry_ = ry; }

protected:
    const char *tagName() const override { return "rect"; }
    void writeGeometry(std::ostream &out) const override;

private:
    double x_ = 0.0;   // Top-left X coordinate
    double y_ = 0.0;   // Top-left Y coordinate
    double width_ = 0.0;
    double height_ = 0.0;
    double rx_ = 0.0;  // X-axis corner radius (for rounded rectangles)
    double ry_ = 0.0;  // Y-axis corner radius (for rounded rectangles)
};
