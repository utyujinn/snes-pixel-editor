#include "ColorPaletteWindow.h"
#include <QApplication>
#include <QDebug>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    // アプリケーション名を設定（これがWM_CLASSになる）
    app.setApplicationName("ColorPaletteApp");
    app.setApplicationDisplayName("Color Palette");

    ColorPaletteWindow window; // クラスをインスタンス化
    window.show();

    return app.exec();
}
