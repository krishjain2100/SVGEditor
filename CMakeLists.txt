cmake_minimum_required(VERSION 3.16)

project(SVGEditor CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)

# Without this, a plain "cmake -B build" would not optimize at all.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Debug or Release" FORCE)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

set(PROJECT_SOURCES
    src/window/mainwindow.cpp
    src/window/ui.cpp
    src/window/files.cpp
    src/window/style_bar.cpp
    src/window/tools.cpp
    src/window/icons.cpp
    src/canvas/canvas.cpp
    src/canvas/draw.cpp
    src/canvas/ellipse_item.cpp
    src/canvas/hexagon_item.cpp
    src/canvas/input.cpp
    src/canvas/items.cpp
    src/canvas/line_item.cpp
    src/canvas/polyline_item.cpp
    src/canvas/rect_item.cpp
    src/canvas/selection.cpp
    src/canvas/shape_item.cpp
    src/canvas/style.cpp
    src/canvas/text_item.cpp
    src/canvas/view.cpp
    src/shapes/graphicsobject.cpp
    src/shapes/hexagon.cpp
    src/shapes/rectangle.cpp
    src/shapes/circle.cpp
    src/shapes/line.cpp
    src/shapes/polyline.cpp
    src/shapes/textshape.cpp
    src/shapes/svg_helpers.cpp
    src/document/document.cpp
    src/document/svgparser.cpp
    src/document/svgwriter.cpp
)

set(PROJECT_HEADERS
    include/window/mainwindow.hpp
    include/window/icons.hpp
    include/canvas/canvas.hpp
    include/canvas/shape_item.hpp
    include/canvas/model_item.hpp
    include/canvas/handle_item.hpp
    include/canvas/resizable_item.hpp
    include/canvas/rect_item.hpp
    include/canvas/ellipse_item.hpp
    include/canvas/line_item.hpp
    include/canvas/polyline_item.hpp
    include/canvas/hexagon_item.hpp
    include/canvas/text_item.hpp
    include/canvas/shape_items.hpp
    include/shapes/graphicsobject.hpp
    include/shapes/radialshape.hpp
    include/shapes/hexagon.hpp
    include/shapes/rectangle.hpp
    include/shapes/circle.hpp
    include/shapes/line.hpp
    include/shapes/polyline.hpp
    include/shapes/textshape.hpp
    include/shapes/svg_helpers.hpp
    include/document/document.hpp
    include/document/svgparser.hpp
    include/document/svgwriter.hpp
)

# Everything except main() lives in a library so the tests can link against it.
add_library(SVGEditorCore STATIC
    ${PROJECT_SOURCES}
    ${PROJECT_HEADERS}
)
target_include_directories(SVGEditorCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(SVGEditorCore PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets)
target_compile_options(SVGEditorCore PRIVATE -Wall -Wextra -pedantic)

add_executable(SVGEditor src/main.cpp)
target_link_libraries(SVGEditor PRIVATE SVGEditorCore)

# The tests are not in the repository. They are built where the file and Qt's test module exist.
include(CTest)
find_package(Qt6 QUIET COMPONENTS Test)
if(BUILD_TESTING AND Qt6Test_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_editor.cpp")
    add_executable(test_editor tests/test_editor.cpp)
    target_link_libraries(test_editor PRIVATE SVGEditorCore Qt6::Test)
    add_test(NAME test_editor COMMAND test_editor)
    set_tests_properties(test_editor PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
