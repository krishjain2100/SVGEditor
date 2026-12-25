#include <QApplication>
#include "window/mainwindow.hpp"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("SVG Editor");
    MainWindow window;
    window.show();
    return app.exec();
}
