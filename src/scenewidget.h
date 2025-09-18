#ifndef SCENEWIDGET_H
#define SCENEWIDGET_H
#include <QWidget>
#include "model.h"
#include "wavesurface.h"
#include "light.h"
#include "camera.h"

class SceneWidget : public QWidget {
    Q_OBJECT
public:
    SceneWidget();

    void setWaterColor(const QColor& color);
    void setShipColor(const QColor& color);
    void setWaveAmplitude(float amplitude);
    void setWaveSpeed(float speed);
    void setWaveSpacing(float spacing);
    void setLightDisplay(bool show);
    void setNormalsDisplay(bool show);

protected:
    void paintEvent(QPaintEvent*) override;

private:
    QColor shipColor = QColor(139, 69, 19);
    QColor waterColor = QColor(0, 128, 255);

    Model model;
    WaveSurface* wave;
    Light* light;
    Camera* cam;
    QTimer* timer;

    bool showLight = false;
    bool showNormals = false;

    float radius = 2.0f;
    float angle = 0.0;
};

#endif // SCENEWIDGET_H
