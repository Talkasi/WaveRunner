#ifndef RENDERER_H
#define RENDERER_H
#include <QVector3D>
#include <QVector4D>
#include <QColor>
#include <QImage>
#include "light.h"
#include "model.h"
#include "camera.h"

#define DEFAULT_COLOR Qt::white

#define DEBUG_SHADOW 1

class Renderer {
public:
    Renderer(int w, int h);

    void clearShadowMap();
    void clear(const QColor& color = DEFAULT_COLOR);

    QImage getFrame() const { return m_frame; }

    QVector3D transformPoint(const QVector3D& p, const QMatrix4x4& mvp);
    QPoint project(const QVector3D& p);

    void setPixel(int x, int y, const QColor& color);

    void drawLine(const QVector3D& start, const QVector3D& end, const QColor& color, const QMatrix4x4& mvp);
    void drawPixelSphere(const QVector3D& center, float radius, const QColor& color, const QMatrix4x4& mvp);

    void drawTriangle(QVector3D p0, QVector3D p1, QVector3D p2,
                                QVector3D n0, QVector3D n1, QVector3D n2,
                                const QColor& color,
                                const QMatrix4x4& mvp,
                                const Light& light, bool is_surface,
                                const std::vector<Model::Vertex>& vertices, const std::vector<Model::Face>& faces, int currentFaceIndex);

    // void drawTriangle(QVector3D p0, QVector3D p1, QVector3D p2,
    //                             QVector3D n0, QVector3D n1, QVector3D n2,
    //                             const QColor& color,
    //                             const QMatrix4x4& mvp,
    //                             const Light& light, bool is_surface);
    void drawTriangle(QVector3D p0, QVector3D p1, QVector3D p2,
                      QVector3D n0, QVector3D n1, QVector3D n2,
                      const QColor& color,
                      const QMatrix4x4& mvp,
                      const Light& light, const Camera& cam, bool is_surface);


    void drawTriangle(QVector3D p0, QVector3D p1, QVector3D p2,
                      QVector3D n0, QVector3D n1, QVector3D n2,
                      const QColor& color,
                      const QMatrix4x4& mvp,
                      const Light& light, bool is_surface = false);

    void shadowTriangle(QVector3D p0, QVector3D p1, QVector3D p2,
                    QVector3D n0, QVector3D n1, QVector3D n2,
                    const QMatrix4x4& mvp, const QMatrix4x4& mvpModel);

    void drawTriangleShadowMap(QVector3D p0, QVector3D p1, QVector3D p2,
                           QVector3D n0, QVector3D n1, QVector3D n2,
                           const QColor& color,
                           const QMatrix4x4& mvp,
                           const Light& light, bool is_surface);

private:
    int m_width;
    int m_height;

    QImage m_frame;
    uint32_t* m_pixels;
    std::vector<float> m_zbuffer;
    std::vector<float> m_shadowMap;
};

#endif // RENDERER_H
