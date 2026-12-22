#include "WiringWindow.hpp"

#include <zener/library/ComponentLibrary.hpp>

#include <QApplication>

int main(int argumentCount, char** arguments)
{
    QApplication application(argumentCount, arguments);
    const zener::library::ComponentLibrary library(ZENER_LIBRARY_DIR);
    WiringWindow window(library);
    window.resize(1200, 750);
    window.show();
    return QApplication::exec();
}
