#pragma once

#include "canvas/canvas.hpp"
#include <QIcon>
#include <QSize>

// Icons drawn in code, so that they are sharp at any scale and follow the theme.
namespace Icons {
    QIcon tool(Canvas::Tool tool, const QColor &color);
    // A square of the given color, crossed out if the color is invalid.
    QIcon swatch(const QColor &color);
    // A line of the given width, as far as it fits.
    QIcon stroke(double width, const QColor &color, const QSize &size);
    // A bent arrow to the left, or to the right for redo.
    QIcon history(bool undo, const QColor &color);
    // Two overlapping squares, of which the front or the back one is filled.
    QIcon stacking(bool front, const QColor &color);
}
