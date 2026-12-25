#include "document/svgwriter.hpp"
#include "shapes/graphicsobject.hpp"
#include <sstream>

std::string SVGWriter::write(const std::vector<ShapePtr> &shapes, double x, double y, double width, double height) {
    std::ostringstream out;
    out.precision(kSvgPrecision);
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" ";
    out << "width=\"" << width << "\" ";
    out << "height=\"" << height << "\" ";
    out << "viewBox=\"" << x << " " << y << " " << width << " " << height << "\">\n";
    for (const auto &shape : shapes) out << "  " << shape->toSVG() << "\n";
    out << "</svg>\n";
    return out.str();
}
