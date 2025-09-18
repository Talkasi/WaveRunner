#include <QApplication>
#include "scenewidget.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    Q_INIT_RESOURCE(res);
    SceneWidget w;
    w.show();
    return app.exec();
}

#include "main.moc"
