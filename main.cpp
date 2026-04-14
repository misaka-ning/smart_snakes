#include "snake_game.h"

#include <QApplication>
#include <QPalette>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setStyle("Fusion");

    QPalette palette;
    palette.setColor(QPalette::Window, QColor(44, 62, 80));
    palette.setColor(QPalette::WindowText, Qt::white);
    palette.setColor(QPalette::Button, QColor(52, 152, 219));
    palette.setColor(QPalette::ButtonText, Qt::white);
    palette.setColor(QPalette::Highlight, QColor(241, 196, 15));
    palette.setColor(QPalette::HighlightedText, Qt::black);
    QApplication::setPalette(palette);

    SnakeGame game;
    game.show();

    return app.exec();
}
