#include <QApplication>
#include "codevaultapp.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setFont(QFont("Segoe UI", 10));
    CodeVaultApp window;
    window.resize(1100, 700);
    window.show();
    return app.exec();
}

