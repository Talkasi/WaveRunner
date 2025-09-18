#include <QTimer>
#include <QPushButton>
#include "scenewidget.h"
#include "controlpanel.h"
#include "renderer.h"

#define WINDOW_W 800
#define WINDOW_H 600

#define TIMER_TIMEOUT_MS 16
#define DELTA_TIME 0.1f

#define DEFAULT_FILE_NAME "/home/talkasi/Documents/CG_cource_work/CODE/res/ship_128_164.stl"
//#define DEFAULT_FILE_NAME "/home/talkasi/Documents/CG_cource_work/CODE/res/simple_boat.stl"

SceneWidget::SceneWidget() {
    setFixedSize(WINDOW_W, WINDOW_H);
    model.loadFromFile(DEFAULT_FILE_NAME);
    wave = new WaveSurface(20, 20, 0.2f);
    light = new Light();
    cam = new Camera();

    QPushButton* controlButton = new QPushButton("Open Control Panel", this);
    controlButton->setGeometry(10, 10, 150, 30);
    connect(controlButton, &QPushButton::clicked, this, [this]() {
        ControlDialog* dialog = new ControlDialog(cam, light, wave, &model, waterColor, shipColor, this);
        connect(dialog, &ControlDialog::waterColorChanged, this, &SceneWidget::setWaterColor);
        connect(dialog, &ControlDialog::shipColorChanged, this, &SceneWidget::setShipColor);
        // connect(dialog, &ControlDialog::waveAmplitudeChanged, this, &SceneWidget::setWaveAmplitude);
        connect(dialog, &ControlDialog::waveSpeedChanged, this, &SceneWidget::setWaveSpeed);
        connect(dialog, &ControlDialog::waveSpacingChanged, this, &SceneWidget::setWaveSpacing);
        // connect(dialog, &ControlDialog::lightDisplayToggled, this, &SceneWidget::setLightDisplay);
        // connect(dialog, &ControlDialog::normalsDisplayToggled, this, &SceneWidget::setNormalsDisplay);
        dialog->show();
    });

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this]() {
        wave->update(DELTA_TIME);
        repaint();
    });

    timer->start(TIMER_TIMEOUT_MS);
}

void SceneWidget::setWaterColor(const QColor& color) {
    waterColor = color;
    repaint();
}

void SceneWidget::setShipColor(const QColor& color) {
    shipColor = color;
    repaint();
}

// void SceneWidget::setWaveAmplitude(float amplitude) {
//     //wave->setAmplitude(amplitude);
//     repaint();
// }

void SceneWidget::setWaveSpeed(float speed) {
    wave->setSpeed(speed);
    repaint();
}

void SceneWidget::setWaveSpacing(float spacing) {
    wave->setSpacing(spacing);
    repaint();
}

// void SceneWidget::setLightDisplay(bool show) {
//     showLight = show;
//     repaint();
// }

// void SceneWidget::setNormalsDisplay(bool show) {
//     showNormals = show;
//     repaint();
// }


#include <algorithm>
#include <cmath>

float distance(const QVector3D& a, const QVector3D& b) {
    return (a - b).length();
}

QVector3D getFaceCentroid(const Model::Face& face, const std::vector<Model::Vertex>& vertices) {
    QVector3D centroid(0, 0, 0);
    for (int index : face.indices) {
        centroid += vertices[index].position;
    }
    return centroid / static_cast<float>(face.indices.size());
}

void sortFacesByLightDistance(std::vector<Model::Face>& faces, const std::vector<Model::Vertex>& vertices, const QVector3D& lightPosition) {
    std::sort(faces.begin(), faces.end(), [&](const Model::Face& a, const Model::Face& b) {
        float distanceA = distance(getFaceCentroid(a, vertices), lightPosition);
        float distanceB = distance(getFaceCentroid(b, vertices), lightPosition);
        return distanceA < distanceB;
    });
}


void SceneWidget::paintEvent(QPaintEvent*) {
    Renderer r(width(), height());
    r.clear(Qt::white);

    float aspect = float(width()) / float(height());
    QMatrix4x4 modelMatrixWater;

    QMatrix4x4 mvpWater = cam->projectionMatrix(aspect) * cam->viewMatrix() * modelMatrixWater;
    // QMatrix4x4 mvpLightWater = light->projectionMatrix(aspect) * light->viewMatrix() * modelMatrixWater;

    QColor waterColor = this->waterColor;
    auto wverts = wave->getTriangles();

    // #pragma omp parallel for
    for (int i = 0; i < (int)wverts.size(); i += 3) {
        r.drawTriangle(wverts[i].pos, wverts[i + 1].pos, wverts[i + 2].pos,
                       wverts[i].normal, wverts[i + 1].normal, wverts[i + 2].normal,
                       waterColor, mvpWater, *light, *cam, true);
    }

    // static float pitch_ship = 0; // Угол поворота
    // static float w = 0; // Угловая скорость
    // static float v = 0;
    // static float dy = 0;

    float mf = 0;
    float f = 0;
    // float mass = 5000;
    for (float x = model.m_min_bound.position.x(); x < model.m_max_bound.position.x(); x += 0.1) {
        for (float z = model.m_min_bound.position.z(); z < model.m_max_bound.position.z(); z += 0.1) {
            float y = wave->getWaveHeight(x, z);
            mf += hypot(x, z) * y;
            f += y;
        }
    }

    float b = mf * model.m_kb / model.m_mass; // Угловое ускорение
    float a = f * model.m_ka / model.m_mass;

    // угловая скорость
    // угол
    model.m_w = b;
    model.m_pitch += model.m_w;

    model.m_v = a;
    model.m_dy += model.m_v;

    QMatrix4x4 modelMatrixShip;
    modelMatrixShip.rotate(model.m_pitch, 0, 0, 1);
    modelMatrixShip.translate(0, model.m_dy - model.m_yoffset, 0);
    QMatrix4x4 mvpShip = cam->projectionMatrix(aspect) * cam->viewMatrix() * modelMatrixShip;
    // QMatrix4x4 mvpLightShip = light->projectionMatrix(aspect) * light->viewMatrix() * modelMatrixShip;

    // qInfo() << b << w << pitch_ship << "||" << a << v << dy;

    if (showNormals) {
        for (int i = 0; i < (int)wverts.size(); i += 3) {
            QVector3D p0 = wverts[i].pos;
            QVector3D p1 = wverts[i + 1].pos;
            QVector3D p2 = wverts[i + 2].pos;
            QVector3D n0 = wverts[i].normal.normalized();
            QVector3D n1 = wverts[i + 1].normal.normalized();
            QVector3D n2 = wverts[i + 2].normal.normalized();

            r.drawLine(p0, p0 + n0 * 0.5f, Qt::green, mvpWater);
            r.drawLine(p1, p1 + n1 * 0.5f, Qt::green, mvpWater);
            r.drawLine(p2, p2 + n2 * 0.5f, Qt::green, mvpWater);
        }
    }

    auto& verts = model.vertices();
    auto& faces = model.faces();

#if 1
    for (auto& f : faces) {
        auto p0 = verts[f.indices[0]].position;
        auto p1 = verts[f.indices[1]].position;
        auto p2 = verts[f.indices[2]].position;
        auto n0 = verts[f.indices[0]].normal;
        auto n1 = verts[f.indices[1]].normal;
        auto n2 = verts[f.indices[2]].normal;
        r.drawTriangle(p0, p1, p2, n0, n1, n2, shipColor, mvpShip, *light);
    }
#else

    QVector3D lightPosition = light->getPosition();
    std::vector<Model::Face> sortedFaces = faces;
    sortFacesByLightDistance(sortedFaces, verts, lightPosition);

    for (size_t i = 0; i < sortedFaces.size(); ++i) {
        auto& f = sortedFaces[i];
        auto p0 = verts[f.indices[0]].position;
        auto p1 = verts[f.indices[1]].position;
        auto p2 = verts[f.indices[2]].position;
        auto n0 = verts[f.indices[0]].normal;
        auto n1 = verts[f.indices[1]].normal;
        auto n2 = verts[f.indices[2]].normal;

        r.drawTriangle(p0, p1, p2, n0, n1, n2, shipColor, mvpShip, *light, false, verts, sortedFaces, static_cast<int>(i));
    }

    // #pragma omp parallel for
    // for (size_t i = 0; i < faces.size(); ++i) {
    //     auto& f = faces[i];
    //     auto p0 = verts[f.indices[0]].position;
    //     auto p1 = verts[f.indices[1]].position;
    //     auto p2 = verts[f.indices[2]].position;
    //     auto n0 = verts[f.indices[0]].normal;
    //     auto n1 = verts[f.indices[1]].normal;
    //     auto n2 = verts[f.indices[2]].normal;

    //     r.drawTriangle(p0, p1, p2, n0, n1, n2, shipColor, mvpShip, *light, false);
    // }

    // r.clearShadowMap();
    // for (size_t i = 0; i < faces.size(); ++i) {
    //     auto& f = faces[i];
    //     auto p0 = verts[f.indices[0]].position;
    //     auto p1 = verts[f.indices[1]].position;
    //     auto p2 = verts[f.indices[2]].position;
    //     auto n0 = verts[f.indices[0]].normal;
    //     auto n1 = verts[f.indices[1]].normal;
    //     auto n2 = verts[f.indices[2]].normal;

    //     r.shadowTriangle(p0, p1, p2, n0, n1, n2, mvpLightShip, mvpShip);
    // }

    // for (size_t i = 0; i < faces.size(); ++i) {
    //     auto& f = faces[i];
    //     auto p0 = verts[f.indices[0]].position;
    //     auto p1 = verts[f.indices[1]].position;
    //     auto p2 = verts[f.indices[2]].position;
    //     auto n0 = verts[f.indices[0]].normal;
    //     auto n1 = verts[f.indices[1]].normal;
    //     auto n2 = verts[f.indices[2]].normal;

    //     r.drawTriangleShadowMap(p0, p1, p2, n0, n1, n2, shipColor, mvpShip, *light, false);
    // }
#endif

    if (showLight) {
        r.drawPixelSphere(light->getPosition(), 10, Qt::yellow, mvpShip);
    }

    if (showNormals) {
        for (auto& f : faces) {
            auto p0 = verts[f.indices[0]].position;
            auto p1 = verts[f.indices[1]].position;
            auto p2 = verts[f.indices[2]].position;
            auto n0 = verts[f.indices[0]].normal.normalized();
            auto n1 = verts[f.indices[1]].normal.normalized();
            auto n2 = verts[f.indices[2]].normal.normalized();

            r.drawLine(p0, p0 + n0, Qt::red, mvpShip);
            r.drawLine(p1, p1 + n1, Qt::red, mvpShip);
            r.drawLine(p2, p2 + n2, Qt::red, mvpShip);
        }
    }

    QPainter p(this);
    p.drawImage(0, 0, r.getFrame());
}

