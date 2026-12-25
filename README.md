# SVG Editor

SVG Editor is a vector graphics application for creating, editing and saving SVG (Scalable Vector Graphics) files. It is built with **C++17** and **Qt 6**, and reads and writes SVG with its own parser.

**The core idea: shapes are never modified in place.** Every edit puts a new shape in the place of the old one. A single undo command therefore covers adding, removing, moving, resizing and restyling, and the drawing, the undo history and the clipboard can safely share the same shapes. See [Architecture](#architecture) for how the parts fit together.

![The editor with a drawing and a selected, rotated rectangle](docs/screenshot.png)

## Features & Usage

### Drawing Tools
The toolbar on the left has one button per tool. Each has a key, shown here in brackets:
* **Select** (V): Select, move and resize shapes. Escape always returns to this tool.
* **Rectangle (R) & Rounded Rectangle (U)**: Click and drag to define bounds.
* **Circle** (C): Drag to define radius.
* **Hexagon** (H): Creates a regular hexagon.
* **Line** (L): Draws a straight line between two points.
* **Freehand** (F): Draws a continuous poly-line following the mouse path. Zoom in to draw finer details.
* **Text** (T): Click anywhere and type. Clicking an existing text edits it.

The drawing area has no edges: scroll in any direction and draw anywhere. A saved picture is 800 x 600, or the size of the opened file, and grows if necessary to show every shape.

### Zooming
Ctrl (Cmd on a Mac) and the mouse wheel, a pinch on a trackpad, the View menu, or the buttons at the bottom right. Fit Drawing shows the whole picture.

Zooming also works in the middle of drawing a shape: the point under the mouse stays in place.

### Editing Capabilities
* **Selection and Resizing**: Click to select items and drag to move them. Selected rectangles, circles, hexagons and freehand strokes show a resize handle on each corner, and lines on each end.
* **Rotation**: Drag the round handle above a selected rectangle, hexagon, freehand stroke or text to turn it. Hold Shift for steps of 15 degrees. A turned shape is resized along its own sides. Lines turn by dragging an end.
* **Text**: Double-click a text to edit it. Enter, Escape or a click elsewhere finishes the edit.
* **Clipboard**: Full Cut/Copy/Paste support. Pasted shapes are selected.
* **Stacking**: Bring to Front and Send to Back, with the buttons in the bar at the top, the Edit menu or a right click on a shape.
* **Styling** (bar at the top, shows the style of the selected shape, or of the next one if nothing is selected):
    * **Fill Colour**: Change the interior colour of shapes, or remove it with No Fill.
    * **Stroke Colour**: Change the outline colour.
    * **Stroke Width**: Pick a width from the list, or use the slider or an exact value. 0 removes the outline.
    * **Font**: Change the font, size, bold and italic of texts. The size can be typed or stepped with - and +. The list has common fonts, and the fonts of the opened file.
* **History** (buttons in the top left corner): Undo/Redo stack for shape creation, deletion and other property changes.

## Build Instructions

### Prerequisites
* CMake 3.16 or higher
* Qt 6 (Core, Gui, Widgets components)
* A C++17 compliant compiler (developed with Clang)

### Build and Run

From the project folder:

```bash
cmake -B build && cmake --build build -j
./build/SVGEditor
```

After changing the code, only `cmake --build build -j` is needed.

This is an optimized build. For debugging, add `-DCMAKE_BUILD_TYPE=Debug` to the first command.

If you move or rename the project folder, delete `build/` and build again.

## Performance

Times in milliseconds on an Apple M4. A 60 Hz screen shows a new picture every 17 ms, so anything below that looks smooth.

| Action | Standard screen | Retina screen |
|---|---|---|
| Open a file with 3,000 shapes | 23 | 23 |
| Save it | 8.8 | 8.8 |
| Paste 3,000 shapes | 12 | 13 |
| Drag one of 3,000 shapes, per mouse move | 0.2 | 0.2 |
| Drag all 3,000 shapes, per mouse move | 8.5 | 23 |
| Scroll by 10 pixels with 3,000 shapes | 0.3 | 0.8 |
| Zoom with 3,000 shapes, per click of + or − | 3.7 | 16 |
| Type a text among 3,000 shapes, per letter | 0.5 | 1.1 |
| Draw a freehand stroke over 3,000 shapes, per mouse move | 0.2 | 0.2 |
| Drag one of 100 very long freehand strokes, per mouse move | 3.3 | 176 |
| Zoom with 100 very long freehand strokes, per click of + or − | 72 | 301 |

Measured with an optimized build that paints into memory instead of a real window; for Retina, with four times as many pixels. The very long strokes have 2,000 points each.

* Only the part of the window that changed is painted again. For a freehand stroke, that is the area around its newest points.
* The slow case is many very long freehand strokes, because each one in the changed area is painted again as a whole.

## Architecture

The code has four layers, and each one only uses the layers below it:

| Folder | Job |
|---|---|
| `window` | Menus, toolbars and dialogs around the drawing |
| `canvas` | Shows the drawing; handles the mouse, the keyboard and zooming |
| `document` | The drawing itself: shapes, undo history, clipboard, opening and saving |
| `shapes` | One class per kind of shape |

Headers are in `include/`, the code is in `src/`. Changes go down as function calls, and the upper layers follow the Document through its signals.

### Document
* **Document** (document/document.hpp): The drawing itself. Owns the shapes, the QUndoStack, the clipboard, and opening and saving files. It does not depend on the Canvas.
    * Every change is a list of shapes before and after it. The undo command puts one or the other into the drawing, whatever the edit was.

### Data Models (Shapes)
All shapes inherit from the abstract base class GraphicsObject.
* **GraphicsObject** (shapes/graphicsobject.hpp): Base class holding the stroke, stroke width, fill and angle, and writing the SVG tag. The angle is saved as an SVG `rotate(...)`, so other programs show it too.
* **RadialShape** (shapes/radialshape.hpp): Center and radius, shared by Circle and Hexagon.
* **Supported Shapes**:
    * **Rectangle**: Supports standard and rounded rectangles (rx, ry).
    * **Circle**: Defined by center (cx, cy) and radius (r).
    * **Hexagon**: A regular polygon implementation.
    * **Line**: Defined by two points (x1, y1 to x2, y2).
    * **Poly-line**: A series of connected points, used for the Freehand tool.
    * **TextShape**: Holds text content and font (family, size, weight, style).

### Parser/Writer
* **SVGParser** (document/svgparser.hpp): Parses raw SVG strings into GraphicsObject instances.
    * Handled tags: rect, circle, line, polyline, polygon (regular hexagons only), text.
    * Anything else in a file (paths, gradients, group styles, transforms other than the rotation of a single shape, ...) is not loaded. The editor lists what was left out when the file is opened, and asks before saving over the file, because that would drop it.
* **SVGWriter** (document/svgwriter.hpp): Serializes GraphicsObject instances back into valid SVG format.

### User Interface (UI)
The UI is driven by MainWindow which manages the toolbar, menu bar, and the central drawing canvas.
* **MainWindow** (window/mainwindow.hpp): Manages the application shell, menus (File, Edit, View), and toolbars.
    * Handles actions like Undo, Redo, Cut, Copy, Paste, and Delete.
    * Manages file operations: New, Open, Save, Save As.
* **Canvas** (canvas/canvas.hpp): A subclass of QGraphicsView that displays a Document.
    * Handles mouse and keyboard input for drawing, selecting, moving, resizing and rotating, and passes finished changes to the Document.
    * Follows the Document's signals to keep the items on screen up to date.
    * Shows the shape being drawn with a temporary item. A freehand stroke is painted directly instead, so that a long one stays fast.
    * Supports multiple tools: Select, Rectangle, Circle, Line, Hexagon, Text, Freehand.

### View Items (Graphics Items)
Bridge classes that render the GraphicsObject models onto the Qt Scene. They inherit from both QGraphicsItem and ShapeItem.
* **ShapeItem**: Interface for interacting with the canvas state.
* **ModelItem**: Connects a Qt item to its shape: shows the shape, and builds the changed shape after the user edits the item.
* **HandleItem**: A ModelItem that is resized and rotated by dragging its handles.
* **ResizableItem**: A HandleItem with a handle on each corner, shared by rectangles, circles, hexagons and freehand strokes.
* **Implementations**: RectItem, EllipseItem, LineItem, PolylineItem, HexagonItem, TextItem.

### Application Entry
* **src/main.cpp**: Initializes the QApplication and displays the MainWindow.
