#include "renderer.h"
#include <QWidget>
#include <QPainter>
#include <QTimer>
#include <QVector3D>
#include <QMatrix4x4>
#include <vector>
#include <cmath>
#include <vector>
#include <thread>
#include <algorithm>
#include <atomic>


static bool rayIntersectsTriangle(const QVector3D& rayOrigin, const QVector3D& rayDir,
                           const QVector3D& v0, const QVector3D& v1, const QVector3D& v2) {
    const float EPSILON = 1e-8;
    QVector3D edge1 = v1 - v0;
    QVector3D edge2 = v2 - v0;
    QVector3D h = QVector3D::crossProduct(rayDir, edge2);
    float a = QVector3D::dotProduct(edge1, h);

    if (fabs(a) < EPSILON) return false;

    float f = 1.0f / a;
    QVector3D s = rayOrigin - v0;
    float u = f * QVector3D::dotProduct(s, h);
    if (u < 0.0f || u > 1.0f) return false;

    QVector3D q = QVector3D::crossProduct(s, edge1);
    float v = f * QVector3D::dotProduct(rayDir, q);
    if (v < 0.0f || u + v > 1.0f) return false;

    float t = f * QVector3D::dotProduct(edge2, q);
    return t > EPSILON;
}

//#define PARALLEL

#ifdef PARALLEL

static bool isInShadow(const QVector3D& point, const QVector3D& lightPos, const std::vector<Model::Vertex>& vertices, const std::vector<Model::Face>& faces, int currentFaceIndex) {
    QVector3D lightDir = (lightPos - point).normalized();
    std::atomic<bool> foundIntersection(false);
    size_t numFaces = faces.size();
    size_t numThreads = std::thread::hardware_concurrency();
    std::vector<std::thread> threads;

    auto checkFaces = [&](size_t start, size_t end) {
        for (size_t i = start; i < end; ++i) {
            if (i == currentFaceIndex) continue;

            const QVector3D& v0 = vertices[faces[i].indices[0]].position;
            const QVector3D& v1 = vertices[faces[i].indices[1]].position;
            const QVector3D& v2 = vertices[faces[i].indices[2]].position;

            if (rayIntersectsTriangle(point, lightDir, v0, v1, v2)) {
                foundIntersection = true;
                return;
            }
        }
    };

    size_t facesPerThread = numFaces / numThreads;
    for (size_t t = 0; t < numThreads; ++t) {
        size_t start = t * facesPerThread;
        size_t end = (t == numThreads - 1) ? numFaces : start + facesPerThread;
        threads.emplace_back(checkFaces, start, end);
    }

    for (auto& thread : threads) {
        thread.join();
    }

    return foundIntersection.load();
}

#else
static bool isInShadow(const QVector3D& point, const QVector3D& lightPos, const std::vector<Model::Vertex>& vertices, const std::vector<Model::Face>& faces, int currentFaceIndex) {
    QVector3D lightDir = (lightPos - point).normalized();
    //#pragma omp parallel for
    for (size_t i = 0; i < faces.size(); ++i) {
        if (i == currentFaceIndex) break; // TODO

        const QVector3D& v0 = vertices[faces[i].indices[0]].position;
        const QVector3D& v1 = vertices[faces[i].indices[1]].position;
        const QVector3D& v2 = vertices[faces[i].indices[2]].position;

        if (rayIntersectsTriangle(point, lightDir, v0, v1, v2)) {
            return true;
        }
    }
    return false;
}

#endif

Renderer::Renderer(int w, int h) : m_width(w), m_height(h) {
    m_frame = QImage(m_width, m_height, QImage::Format_ARGB32);
    m_frame.fill(Qt::white);
    m_zbuffer.resize(m_width * m_height, std::numeric_limits<float>::max());
    m_shadowMap.resize(m_width * m_height, std::numeric_limits<float>::max());
    m_pixels = reinterpret_cast<uint32_t*>(m_frame.bits());
}

void Renderer::clear(const QColor& color) {
    uint32_t c = qRgba(color.red(), color.green(), color.blue(), color.alpha());

    for (int i = 0; i < m_width * m_height; ++i) {
        m_pixels[i] = c;
        m_zbuffer[i] = std::numeric_limits<float>::max();
    }
}

void Renderer::clearShadowMap() {
    for (int i = 0; i < m_width * m_height; ++i) {
        m_shadowMap[i] = std::numeric_limits<float>::max();
    }
}

QVector3D Renderer::transformPoint(const QVector3D& p, const QMatrix4x4& mvp) {
    QVector4D hp = mvp * QVector4D(p, 1.0);

    if (hp.w() == 1.0f)
        return QVector3D(hp.x(), hp.y(), hp.z());

    return QVector3D(hp.x() / hp.w(), hp.y() / hp.w(), hp.z() / hp.w());
}

void Renderer::setPixel(int x, int y, const QColor& color) {
    if (x >= 0 && x < m_width && y >= 0 && y < m_height) {
        m_pixels[y * m_width + x] = qRgba(color.red(), color.green(), color.blue(), color.alpha());
    }
}

QPoint Renderer::project(const QVector3D& p) {
    int sx = static_cast<int>((p.x() * 0.5f + 0.5f) * m_width);
    int sy = static_cast<int>(((-p.y()) * 0.5f + 0.5f) * m_height);

    return QPoint(sx, sy);
}

void Renderer::drawLine(const QVector3D& start, const QVector3D& end, const QColor& color, const QMatrix4x4& mvp) {
    QVector3D transformedStart, transformedEnd;
    QPoint p0, p1;

    transformedStart = transformPoint(start, mvp);
    transformedEnd = transformPoint(end, mvp);

    p0 = project(transformedStart);
    p1 = project(transformedEnd);

    int x0 = p0.x();
    int y0 = p0.y();
    int x1 = p1.x();
    int y1 = p1.y();

    int dx = x1 - x0;
    int dy = y1 - y0;
    int steps = std::max(std::abs(dx), std::abs(dy));

    float xIncrement = dx / (float)steps;
    float yIncrement = dy / (float)steps;

    float x = x0;
    float y = y0;

    uint32_t c = qRgba(color.red(), color.green(), color.blue(), color.alpha());

    for (int i = 0; i <= steps; ++i) {
        if (x >= 0 && x < m_width && y >= 0 && y < m_height) {
            m_pixels[int(y) * m_width + int(x)] = c;
        }
        x += xIncrement;
        y += yIncrement;
    }
}

void Renderer::drawPixelSphere(const QVector3D& center, float radius, const QColor& color, const QMatrix4x4& mvp) {
    QVector3D screenCenter;
    QPoint screenPos;

    screenCenter = transformPoint(center, mvp);
    screenPos = project(screenCenter);

    int centerX = screenPos.x();
    int centerY = screenPos.y();

    if (centerX < 0 || centerX >= m_width || centerY < 0 || centerY >= m_height) {
        return;
    }

    for (int y = -radius; y <= radius; ++y) {
        for (int x = -radius; x <= radius; ++x) {
            if (x * x + y * y <= radius * radius) {
                int pixelX = centerX + x;
                int pixelY = centerY + y;

                if (pixelX >= 0 && pixelX < m_width && pixelY >= 0 && pixelY < m_height) {
                    m_pixels[pixelY * m_width + pixelX] = qRgba(color.red(), color.green(), color.blue(), color.alpha());
                }
            }
        }
    }
}


#if 1

#define PARALLEL_DRAW
#ifdef PARALLEL_DRAW

#if 0
void Renderer::drawTriangle(QVector3D p0, QVector3D p1, QVector3D p2,
                            QVector3D n0, QVector3D n1, QVector3D n2,
                            const QColor& color,
                            const QMatrix4x4& mvp,
                            const Light& light, bool is_surface,
                            const std::vector<Model::Vertex>& vertices, const std::vector<Model::Face>& faces, int currentFaceIndex)
{
    QVector3D tp0 = transformPoint(p0, mvp);
    QVector3D tp1 = transformPoint(p1, mvp);
    QVector3D tp2 = transformPoint(p2, mvp);
    QPoint s0 = project(tp0);
    QPoint s1 = project(tp1);
    QPoint s2 = project(tp2);

    if (s1 == s2 || s2 == s0 || s0 == s1) return;

    auto edgeFunction = [](const QPoint& a, const QPoint& b, const QPoint& c) {
        return (c.x() - a.x()) * (b.y() - a.y()) - (c.y() - a.y()) * (b.x() - a.x());
    };

    float area = edgeFunction(s0, s1, s2);
    if (area < 0) {
        std::swap(s1, s2);
        std::swap(tp1, tp2);
        std::swap(n1, n2);
        area = -area;
    }
    if (area <= 0.0f) return;

    QVector3D lightDir = (light.getPosition() - p0).normalized();
    float intensity = std::max(is_surface ? -QVector3D::dotProduct(n0.normalized(), lightDir) : 0, QVector3D::dotProduct(n0.normalized(), lightDir)) + 0.5f;

    QColor shadedColor = QColor(
        std::min(255, int(color.red() * intensity)),
        std::min(255, int(color.green() * intensity)),
        std::min(255, int(color.blue() * intensity)),
        color.alpha()
        );

    uint32_t c = qRgba(shadedColor.red(), shadedColor.green(), shadedColor.blue(), shadedColor.alpha());

    int minx = std::max(0, std::min({ s0.x(), s1.x(), s2.x() }));
    int maxx = std::min(m_width - 1, std::max({ s0.x(), s1.x(), s2.x() }));
    int miny = std::max(0, std::min({ s0.y(), s1.y(), s2.y() }));
    int maxy = std::min(m_height - 1, std::max({ s0.y(), s1.y(), s2.y() }));

    std::vector<std::thread> threads;
    std::atomic<bool> shadowed;

    auto drawRow = [&](int y) {
        uint32_t* row = m_pixels + y * m_width;
        float* zrow = m_zbuffer.data() + y * m_width;
        for (int x = minx; x <= maxx; ++x) {
            QPoint p(x, y);
            float w0 = edgeFunction(s1, s2, p);
            float w1 = edgeFunction(s2, s0, p);
            float w2 = edgeFunction(s0, s1, p);

            if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                w0 /= area;
                w1 /= area;
                w2 /= area;

                float z = w0 * tp0.z() + w1 * tp1.z() + w2 * tp2.z();

                if (z < zrow[x]) {
                    zrow[x] = z;
                    shadowed = isInShadow(w0 * p0 + w1 * p1 + w2 * p2, light.getPosition(), vertices, faces, currentFaceIndex);
                    row[x] = shadowed ? qRgba(shadedColor.red() * 0.6f, shadedColor.green() * 0.6f, shadedColor.blue() * 0.6f, shadedColor.alpha()) : c;
                }
            }
        }
    };

    for (int y = miny; y <= maxy; ++y) {
        threads.emplace_back(drawRow, y);
    }

    for (auto& thread : threads) {
        thread.join();
    }
}
#else

void Renderer::drawTriangle(QVector3D p0, QVector3D p1, QVector3D p2,
                            QVector3D n0, QVector3D n1, QVector3D n2,
                            const QColor& color,
                            const QMatrix4x4& mvp,
                            const Light& light, bool is_surface,
                            const std::vector<Model::Vertex>& vertices, const std::vector<Model::Face>& faces, int currentFaceIndex)
{
    QVector3D tp0 = transformPoint(p0, mvp);
    QVector3D tp1 = transformPoint(p1, mvp);
    QVector3D tp2 = transformPoint(p2, mvp);
    QPoint s0 = project(tp0);
    QPoint s1 = project(tp1);
    QPoint s2 = project(tp2);

    if (s1 == s2 || s2 == s0 || s0 == s1) return;

    auto edgeFunction = [](const QPoint& a, const QPoint& b, const QPoint& c) {
        return (c.x() - a.x()) * (b.y() - a.y()) - (c.y() - a.y()) * (b.x() - a.x());
    };

    float area = edgeFunction(s0, s1, s2);
    if (area < 0) {
        std::swap(s1, s2);
        std::swap(tp1, tp2);
        std::swap(n1, n2);
        area = -area;
    }
    if (area <= 0.0f) return;

    QVector3D lightDir = (light.getPosition() - p0).normalized();
    float intensity = std::max(is_surface ? -QVector3D::dotProduct(n0.normalized(), lightDir) : 0, QVector3D::dotProduct(n0.normalized(), lightDir)) + 0.5f;

    QColor shadedColor = QColor(
        std::min(255, int(color.red() * intensity)),
        std::min(255, int(color.green() * intensity)),
        std::min(255, int(color.blue() * intensity)),
        color.alpha()
        );

    uint32_t c = qRgba(shadedColor.red(), shadedColor.green(), shadedColor.blue(), shadedColor.alpha());

    int minx = std::max(0, std::min({ s0.x(), s1.x(), s2.x() }));
    int maxx = std::min(m_width - 1, std::max({ s0.x(), s1.x(), s2.x() }));
    int miny = std::max(0, std::min({ s0.y(), s1.y(), s2.y() }));
    int maxy = std::min(m_height - 1, std::max({ s0.y(), s1.y(), s2.y() }));

    int numThreads = std::thread::hardware_concurrency();
    std::vector<std::thread> threads;
    std::atomic<bool> shadowed;

    auto drawRows = [&](int startY, int endY) {
        for (int y = startY; y <= endY; ++y) {
            uint32_t* row = m_pixels + y * m_width;
            float* zrow = m_zbuffer.data() + y * m_width;
            for (int x = minx; x <= maxx; ++x) {
                QPoint p(x, y);
                float w0 = edgeFunction(s1, s2, p);
                float w1 = edgeFunction(s2, s0, p);
                float w2 = edgeFunction(s0, s1, p);

                if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                    w0 /= area;
                    w1 /= area;
                    w2 /= area;

                    float z = w0 * tp0.z() + w1 * tp1.z() + w2 * tp2.z();

                    if (z < zrow[x]) {
                        zrow[x] = z;
                        shadowed = isInShadow(w0 * p0 + w1 * p1 + w2 * p2, light.getPosition(), vertices, faces, currentFaceIndex);
                        row[x] = shadowed ? qRgba(shadedColor.red() * 0.6f, shadedColor.green() * 0.6f, shadedColor.blue() * 0.6f, shadedColor.alpha()) : c;
                    }
                }
            }
        }
    };

    int totalRows = maxy - miny + 1;
    int rowsPerThread = totalRows / numThreads;

    for (int t = 0; t < numThreads; ++t) {
        int startY = miny + t * rowsPerThread;
        int endY = (t == numThreads - 1) ? maxy : startY + rowsPerThread - 1;
        threads.emplace_back(drawRows, startY, endY);
    }

    for (auto& thread : threads) {
        thread.join();
    }
}


#endif

#else
void Renderer::drawTriangle(QVector3D p0, QVector3D p1, QVector3D p2,
                            QVector3D n0, QVector3D n1, QVector3D n2,
                            const QColor& color,
                            const QMatrix4x4& mvp,
                            const Light& light, bool is_surface,
                            const std::vector<Model::Vertex>& vertices, const std::vector<Model::Face>& faces, int currentFaceIndex)
{
    QVector3D tp0 = transformPoint(p0, mvp);
    QVector3D tp1 = transformPoint(p1, mvp);
    QVector3D tp2 = transformPoint(p2, mvp);
    QPoint s0 = project(tp0);
    QPoint s1 = project(tp1);
    QPoint s2 = project(tp2);

    if (s1 == s2 || s2 == s0 || s0 == s1) return;

    auto edgeFunction = [](const QPoint& a, const QPoint& b, const QPoint& c) {
        return (c.x() - a.x()) * (b.y() - a.y()) - (c.y() - a.y()) * (b.x() - a.x());
    };

    float area = edgeFunction(s0, s1, s2);
    if (area < 0) {
        std::swap(s1, s2);
        std::swap(tp1, tp2);
        std::swap(n1, n2);
        area = -area;
    }
    if (area <= 0.0f) return;

    QVector3D lightDir = (light.getPosition() - p0).normalized();
    float intensity = std::max(is_surface ? -QVector3D::dotProduct(n0.normalized(), lightDir) : 0, QVector3D::dotProduct(n0.normalized(), lightDir)) + 0.5f;

    QColor shadedColor = QColor(
        std::min(255, int(color.red() * intensity)),
        std::min(255, int(color.green() * intensity)),
        std::min(255, int(color.blue() * intensity)),
        color.alpha()
        );

    uint32_t c = qRgba(shadedColor.red(), shadedColor.green(), shadedColor.blue(), shadedColor.alpha());

    int minx = std::max(0, std::min({ s0.x(), s1.x(), s2.x() }));
    int maxx = std::min(m_width - 1, std::max({ s0.x(), s1.x(), s2.x() }));
    int miny = std::max(0, std::min({ s0.y(), s1.y(), s2.y() }));
    int maxy = std::min(m_height - 1, std::max({ s0.y(), s1.y(), s2.y() }));

    for (int y = miny; y <= maxy; ++y) {
        uint32_t* row = m_pixels + y * m_width;
        float* zrow = m_zbuffer.data() + y * m_width;
        for (int x = minx; x <= maxx; ++x) {
            QPoint p(x, y);
            float w0 = edgeFunction(s1, s2, p);
            float w1 = edgeFunction(s2, s0, p);
            float w2 = edgeFunction(s0, s1, p);

            if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                w0 /= area;
                w1 /= area;
                w2 /= area;

                float z = w0 * tp0.z() + w1 * tp1.z() + w2 * tp2.z();

                if (z < zrow[x]) {
                    zrow[x] = z;
                    bool shadowed = isInShadow(w0 * p0 + w1 * p1 + w2 * p2, light.getPosition(), vertices, faces, currentFaceIndex);
                    row[x] = shadowed ?
                                 qRgba(shadedColor.red() * 0.6f, shadedColor.green() * 0.6f, shadedColor.blue() * 0.6f, shadedColor.alpha()) :
                                 c;
                }
            }
        }
    }
}

#endif

void Renderer::drawTriangle(QVector3D p0, QVector3D p1, QVector3D p2,
                  QVector3D n0, QVector3D n1, QVector3D n2,
                  const QColor& color,
                  const QMatrix4x4& mvp,
                  const Light& light, bool is_surface)
{
    QVector3D tp0, tp1, tp2;
    QPoint s0, s1, s2;

    tp0 = transformPoint(p0, mvp);
    tp1 = transformPoint(p1, mvp);
    tp2 = transformPoint(p2, mvp);
    s0 = project(tp0);
    s1 = project(tp1);
    s2 = project(tp2);

    if (s1 == s2 || s2 == s0 || s0 == s1) return;

    auto edgeFunction = [](const QPoint& a, const QPoint& b, const QPoint& c) {
        return (c.x() - a.x()) * (b.y() - a.y()) - (c.y() - a.y()) * (b.x() - a.x());
    };

    float area = (float)edgeFunction(s0, s1, s2);
    if (area < 0) {
        std::swap(s1, s2);
        std::swap(tp1, tp2);
        std::swap(n1, n2);
        area = -area;
    }
    if (std::fabs(area) < 0.0f) return;

    QVector3D lightDir = (light.getPosition() - p0).normalized();
    float ambientIntensity = 0.5f;
    float intensity = std::max(is_surface ? -QVector3D::dotProduct(n0.normalized(), lightDir) : 0, QVector3D::dotProduct(n0.normalized(), lightDir));
    intensity += ambientIntensity;

    QColor shadedColor = QColor(
        std::min(255, int(color.red() * intensity)),
        std::min(255, int(color.green() * intensity)),
        std::min(255, int(color.blue() * intensity)),
        color.alpha()
        );

    uint32_t c = qRgba(shadedColor.red(), shadedColor.green(), shadedColor.blue(), shadedColor.alpha());

    int minx = std::min({ s0.x(), s1.x(), s2.x() });
    int maxx = std::max({ s0.x(), s1.x(), s2.x() });
    int miny = std::min({ s0.y(), s1.y(), s2.y() });
    int maxy = std::max({ s0.y(), s1.y(), s2.y() });

    if (minx < 0) minx = 0;
    if (miny < 0) miny = 0;
    if (maxx >= m_width) maxx = m_width - 1;
    if (maxy >= m_height) maxy = m_height - 1;

    if (minx >= m_width) return;
    if (miny >= m_height) return;
    if (maxx < 0) return;
    if (maxy < 0) return;
    if (minx == maxx) return;
    if (miny == maxy) return;

    for (int y = miny; y <= maxy; ++y) {
        uint32_t* row = m_pixels + y * m_width;
        float* zrow = m_zbuffer.data() + y * m_width;
        for (int x = minx; x <= maxx; ++x) {
            QPoint p(x, y);
            float w0 = (float)edgeFunction(s1, s2, p);
            float w1 = (float)edgeFunction(s2, s0, p);
            float w2 = (float)edgeFunction(s0, s1, p);

            if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                w0 /= area;
                w1 /= area;
                w2 /= area;

                float z = w0 * tp0.z() + w1 * tp1.z() + w2 * tp2.z();

                int index = x;
                if (z < zrow[index]) {
                    zrow[index] = z;
                    row[index] = c;
                }
            }
        }
    }
}


void Renderer::drawTriangle(QVector3D p0, QVector3D p1, QVector3D p2,
                            QVector3D n0, QVector3D n1, QVector3D n2,
                            const QColor& color,
                            const QMatrix4x4& mvp,
                            const Light& light, const Camera& cam, bool is_surface)
{
    QVector3D tp0, tp1, tp2;
    QPoint s0, s1, s2;

    tp0 = transformPoint(p0, mvp);
    tp1 = transformPoint(p1, mvp);
    tp2 = transformPoint(p2, mvp);
    s0 = project(tp0);
    s1 = project(tp1);
    s2 = project(tp2);

    if (s1 == s2 || s2 == s0 || s0 == s1) return;

    auto edgeFunction = [](const QPoint& a, const QPoint& b, const QPoint& c) {
        return (c.x() - a.x()) * (b.y() - a.y()) - (c.y() - a.y()) * (b.x() - a.x());
    };

    float area = (float)edgeFunction(s0, s1, s2);
    if (area < 0) {
        std::swap(s1, s2);
        std::swap(tp1, tp2);
        std::swap(n1, n2);
        area = -area;
    }
    if (std::fabs(area) < 0.0f) return;

    QVector3D lightDir = (light.getPosition() - p0).normalized();
    QVector3D viewDir = (cam.getCenter() - cam.getEye()).normalized();
    float ambientIntensity = 0.5f;

// #define GLANZE
#ifdef GLANZE
    float diffIntensity = std::max(is_surface ? -QVector3D::dotProduct(n0.normalized(), lightDir) : 0, QVector3D::dotProduct(n0.normalized(), lightDir));
    diffIntensity += ambientIntensity;

    QVector3D reflectDir = (2 * QVector3D::dotProduct(n0.normalized(), lightDir) * n0.normalized() - lightDir).normalized();
    float specIntensity = std::pow(std::max(QVector3D::dotProduct(reflectDir, viewDir), 0.0f), 72);

    float intensity = diffIntensity + specIntensity;

    QColor shadedColor = QColor(
        std::min(255, int(color.red() * intensity)),
        std::min(255, int(color.green() * intensity)),
        std::min(255, int(color.blue() * intensity)),
        color.alpha()
        );
#endif

#ifndef GLANZE
    float diffIntensity = std::max(is_surface ? -QVector3D::dotProduct(n0.normalized(), lightDir) : 0, QVector3D::dotProduct(n0.normalized(), lightDir));
    diffIntensity += ambientIntensity;

    QVector3D reflectDir = (2 * QVector3D::dotProduct(n0.normalized(), lightDir) * n0.normalized() - lightDir).normalized();
    float specIntensity = std::pow(std::max(QVector3D::dotProduct(reflectDir, viewDir), 0.0f), 8);

    QColor lightColor = light.getColor();

    float rDiff = diffIntensity * lightColor.red() / 255.0f;
    float gDiff = diffIntensity * lightColor.green() / 255.0f;
    float bDiff = diffIntensity * lightColor.blue() / 255.0f;

    float rSpec = specIntensity * lightColor.red() / 255.0f;
    float gSpec = specIntensity * lightColor.green() / 255.0f;
    float bSpec = specIntensity * lightColor.blue() / 255.0f;

    QColor shadedColor = QColor(
        std::min(255, int(color.red() * (rDiff + rSpec))),
        std::min(255, int(color.green() * (gDiff + gSpec))),
        std::min(255, int(color.blue() * (bDiff + bSpec))),
        color.alpha()
        );
#endif

    uint32_t c = qRgba(shadedColor.red(), shadedColor.green(), shadedColor.blue(), shadedColor.alpha());

    int minx = std::min({ s0.x(), s1.x(), s2.x() });
    int maxx = std::max({ s0.x(), s1.x(), s2.x() });
    int miny = std::min({ s0.y(), s1.y(), s2.y() });
    int maxy = std::max({ s0.y(), s1.y(), s2.y() });

    if (minx < 0) minx = 0;
    if (miny < 0) miny = 0;
    if (maxx >= m_width) maxx = m_width - 1;
    if (maxy >= m_height) maxy = m_height - 1;

    if (minx >= m_width) return;
    if (miny >= m_height) return;
    if (maxx < 0) return;
    if (maxx < 0) return;
    if (maxy < 0) return;
    if (minx == maxx) return;
    if (miny == maxy) return;

    for (int y = miny; y <= maxy; ++y) {
        uint32_t* row = m_pixels + y * m_width;
        float* zrow = m_zbuffer.data() + y * m_width;
        for (int x = minx; x <= maxx; ++x) {
            QPoint p(x, y);
            float w0 = (float)edgeFunction(s1, s2, p);
            float w1 = (float)edgeFunction(s2, s0, p);
            float w2 = (float)edgeFunction(s0, s1, p);

            if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                w0 /= area;
                w1 /= area;
                w2 /= area;

                float z = w0 * tp0.z() + w1 * tp1.z() + w2 * tp2.z();

                int index = x;
                if (z < zrow[index]) {
                    zrow[index] = z;
                    row[index] = c;
                }
            }
        }
    }
}



#elif 4

bool Renderer::pixelIsNotCovered(QVector3D& point,
                                 std::vector<Model::Vertex>& verts,
                                 std::vector<Model::Face>& faces,
                                 QVector3D& lightDir) {
    // for (auto& f : faces) {
    //     auto p0 = verts[f.indices[0]].position;
    //     auto p1 = verts[f.indices[1]].position;
    //     auto p2 = verts[f.indices[2]].position;
    //     auto n0 = verts[f.indices[0]].normal;
    //     auto n1 = verts[f.indices[1]].normal;
    //     auto n2 = verts[f.indices[2]].normal;

    //     for
    // }

    return true;
}

void Renderer::drawTriangle(QVector3D p0, QVector3D p1, QVector3D p2,
                            QVector3D n0, QVector3D n1, QVector3D n2,
                            const QColor& color,
                            const QMatrix4x4& mvp,
                            const Light& light, bool is_surface)
{
    QVector3D tp0, tp1, tp2;
    QPoint s0, s1, s2;

    tp0 = transformPoint(p0, mvp);
    tp1 = transformPoint(p1, mvp);
    tp2 = transformPoint(p2, mvp);
    s0 = project(tp0);
    s1 = project(tp1);
    s2 = project(tp2);

    if (s1 == s2 || s2 == s0 || s0 == s1) return;

    auto edgeFunction = [](const QPoint& a, const QPoint& b, const QPoint& c) {
        return (c.x() - a.x()) * (b.y() - a.y()) - (c.y() - a.y()) * (b.x() - a.x());
    };

    float area = (float)edgeFunction(s0, s1, s2);
    if (area < 0) {
        std::swap(s1, s2);
        std::swap(tp1, tp2);
        std::swap(n1, n2);
        area = -area;
    }
    if (std::fabs(area) < 0.0f) return;

    int minx = std::min({ s0.x(), s1.x(), s2.x() });
    int maxx = std::max({ s0.x(), s1.x(), s2.x() });
    int miny = std::min({ s0.y(), s1.y(), s2.y() });
    int maxy = std::max({ s0.y(), s1.y(), s2.y() });

    if (minx < 0) minx = 0;
    if (miny < 0) miny = 0;
    if (maxx >= m_width) maxx = m_width - 1;
    if (maxy >= m_height) maxy = m_height - 1;

    if (minx >= m_width) return;
    if (miny >= m_height) return;
    if (maxx < 0) return;
    if (maxy < 0) return;
    if (minx == maxx) return;
    if (miny == maxy) return;

    for (int y = miny; y <= maxy; ++y) {
        uint32_t* row = m_pixels + y * m_width;
        float* zrow = m_zbuffer.data() + y * m_width;
        for (int x = minx; x <= maxx; ++x) {
            QPoint p(x, y);
            float w0 = (float)edgeFunction(s1, s2, p);
            float w1 = (float)edgeFunction(s2, s0, p);
            float w2 = (float)edgeFunction(s0, s1, p);

            if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                w0 /= area;
                w1 /= area;
                w2 /= area;

                float z = w0 * tp0.z() + w1 * tp1.z() + w2 * tp2.z();

                int index = x;
                if (z < zrow[index]) {
                    zrow[index] = z;

                    QColor shadedColor;
                    QVector3D interpolatedNormal = (w0 * n0 + w1 * n1 + w2 * n2).normalized();

                    QVector3D lightDir = (light.getPosition() - (w0 * p0 + w1 * p1 + w2 * p2)).normalized();
                    float ambientIntensity = 0.5f;
                    if (pixelIsNotCovered()) {
                        float diffuseIntensity = std::max(QVector3D::dotProduct(interpolatedNormal, lightDir), is_surface ? -QVector3D::dotProduct(interpolatedNormal, lightDir) : 0.0f);
                        float intensity = ambientIntensity + diffuseIntensity;

                        shadedColor = QColor(
                            std::min(255, int(color.red() * intensity)),
                            std::min(255, int(color.green() * intensity)),
                            std::min(255, int(color.blue() * intensity)),
                            color.alpha()
                            );
                    } else {
                        shadedColor = QColor(
                            std::min(255, int(color.red() * ambientIntensity)),
                            std::min(255, int(color.green() * ambientIntensity)),
                            std::min(255, int(color.blue() * ambientIntensity)),
                            color.alpha()
                            );
                    }


                    row[index] = qRgba(shadedColor.red(), shadedColor.green(), shadedColor.blue(), shadedColor.alpha());
                }
            }
        }
    }
}
#else
void Renderer::drawTriangle(QVector3D p0, QVector3D p1, QVector3D p2,
                            QVector3D n0, QVector3D n1, QVector3D n2,
                            const QColor& color,
                            const QMatrix4x4& mvp,
                            const Light& light, bool is_surface)
{
    QVector3D tp0, tp1, tp2;
    QPoint s0, s1, s2;

    tp0 = transformPoint(p0, mvp);
    tp1 = transformPoint(p1, mvp);
    tp2 = transformPoint(p2, mvp);
    s0 = project(tp0);
    s1 = project(tp1);
    s2 = project(tp2);

    if (s1 == s2 || s2 == s0 || s0 == s1) return;

    auto edgeFunction = [](const QPoint& a, const QPoint& b, const QPoint& c) {
        return (c.x() - a.x()) * (b.y() - a.y()) - (c.y() - a.y()) * (b.x() - a.x());
    };

    float area = (float)edgeFunction(s0, s1, s2);
    if (area < 0) {
        std::swap(s1, s2);
        std::swap(tp1, tp2);
        std::swap(n1, n2);
        area = -area;
    }
    if (std::fabs(area) < 0.0f) return;

    int minx = std::min({ s0.x(), s1.x(), s2.x() });
    int maxx = std::max({ s0.x(), s1.x(), s2.x() });
    int miny = std::min({ s0.y(), s1.y(), s2.y() });
    int maxy = std::max({ s0.y(), s1.y(), s2.y() });

    if (minx < 0) minx = 0;
    if (miny < 0) miny = 0;
    if (maxx >= m_width) maxx = m_width - 1;
    if (maxy >= m_height) maxy = m_height - 1;

    if (minx >= m_width) return;
    if (miny >= m_height) return;
    if (maxx < 0) return;
    if (maxy < 0) return;
    if (minx == maxx) return;
    if (miny == maxy) return;

    for (int y = miny; y <= maxy; ++y) {
        uint32_t* row = m_pixels + y * m_width;
        float* zrow = m_zbuffer.data() + y * m_width;
        for (int x = minx; x <= maxx; ++x) {
            QPoint p(x, y);
            float w0 = (float)edgeFunction(s1, s2, p);
            float w1 = (float)edgeFunction(s2, s0, p);
            float w2 = (float)edgeFunction(s0, s1, p);

            if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                w0 /= area;
                w1 /= area;
                w2 /= area;

                float z = w0 * tp0.z() + w1 * tp1.z() + w2 * tp2.z();

                int index = x;
                if (z < zrow[index]) {
                    zrow[index] = z;

                    QVector3D interpolatedNormal = (w0 * n0 + w1 * n1 + w2 * n2).normalized();

                    QVector3D lightDir = (light.getPosition() - (w0 * p0 + w1 * p1 + w2 * p2)).normalized();
                    float ambientIntensity = 0.5f;
                    float diffuseIntensity = std::max(QVector3D::dotProduct(interpolatedNormal, lightDir), is_surface ? -QVector3D::dotProduct(interpolatedNormal, lightDir) : 0.0f);
                    float intensity = ambientIntensity + diffuseIntensity;

                    QColor shadedColor = QColor(
                        std::min(255, int(color.red() * intensity)),
                        std::min(255, int(color.green() * intensity)),
                        std::min(255, int(color.blue() * intensity)),
                        color.alpha()
                        );

                    uint32_t c = qRgba(shadedColor.red(), shadedColor.green(), shadedColor.blue(), shadedColor.alpha());

                    row[index] = c;
                }
            }
        }
    }
}
#endif

void Renderer::shadowTriangle(QVector3D p0, QVector3D p1, QVector3D p2,
                            QVector3D n0, QVector3D n1, QVector3D n2,
                            const QMatrix4x4& mvp, const QMatrix4x4& mvpModel)
{
    QVector3D tp0, tp1, tp2;
    QPoint s0, s1, s2;

    tp0 = transformPoint(p0, mvp);
    tp1 = transformPoint(p1, mvp);
    tp2 = transformPoint(p2, mvp);
    s0 = project(tp0);
    s1 = project(tp1);
    s2 = project(tp2);

    QVector3D tp0m, tp1m, tp2m;
    QPoint s0m, s1m, s2m;

    tp0m = transformPoint(p0, mvp);
    tp1m = transformPoint(p1, mvp);
    tp2m = transformPoint(p2, mvp);
    s0m = project(tp0m);
    s1m = project(tp1m);
    s2m = project(tp2m);

    if (s1 == s2 || s2 == s0 || s0 == s1) return;

    auto edgeFunction = [](const QPoint& a, const QPoint& b, const QPoint& c) {
        return (c.x() - a.x()) * (b.y() - a.y()) - (c.y() - a.y()) * (b.x() - a.x());
    };

    float area = (float)edgeFunction(s0, s1, s2);
    if (area < 0) {
        std::swap(s1, s2);
        std::swap(tp1, tp2);
        std::swap(n1, n2);
        area = -area;
    }
    if (std::fabs(area) < 0.0f) return;

    int minx = std::min({ s0.x(), s1.x(), s2.x() });
    int maxx = std::max({ s0.x(), s1.x(), s2.x() });
    int miny = std::min({ s0.y(), s1.y(), s2.y() });
    int maxy = std::max({ s0.y(), s1.y(), s2.y() });

    if (minx < 0) minx = 0;
    if (miny < 0) miny = 0;
    if (maxx >= m_width) maxx = m_width - 1;
    if (maxy >= m_height) maxy = m_height - 1;

    if (minx >= m_width) return;
    if (miny >= m_height) return;
    if (maxx < 0) return;
    if (maxy < 0) return;
    if (minx == maxx) return;
    if (miny == maxy) return;

    for (int y = miny; y <= maxy; ++y) {
        uint32_t* row = m_pixels + y * m_width;
        float* zrow = m_shadowMap.data() + y * m_width;
        for (int x = minx; x <= maxx; ++x) {
            QPoint p(x, y);
            float w0 = (float)edgeFunction(s1, s2, p);
            float w1 = (float)edgeFunction(s2, s0, p);
            float w2 = (float)edgeFunction(s0, s1, p);

            if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                w0 /= area;
                w1 /= area;
                w2 /= area;

                float z = w0 * tp0.z() + w1 * tp1.z() + w2 * tp2.z();

                int index = x;
                if (z < zrow[index]) {
                    zrow[index] = z;
                    row[index] = qRgba(0, 255, 0, 255);
                }
            }
        }
    }
}

void Renderer::drawTriangleShadowMap(QVector3D p0, QVector3D p1, QVector3D p2,
                            QVector3D n0, QVector3D n1, QVector3D n2,
                            const QColor& color,
                            const QMatrix4x4& mvp,
                            const Light& light, bool is_surface)
{
    QVector3D tp0, tp1, tp2;
    QPoint s0, s1, s2;

    tp0 = transformPoint(p0, mvp);
    tp1 = transformPoint(p1, mvp);
    tp2 = transformPoint(p2, mvp);
    s0 = project(tp0);
    s1 = project(tp1);
    s2 = project(tp2);

    if (s1 == s2 || s2 == s0 || s0 == s1) return;

    auto edgeFunction = [](const QPoint& a, const QPoint& b, const QPoint& c) {
        return (c.x() - a.x()) * (b.y() - a.y()) - (c.y() - a.y()) * (b.x() - a.x());
    };

    float area = (float)edgeFunction(s0, s1, s2);
    if (area < 0) {
        std::swap(s1, s2);
        std::swap(tp1, tp2);
        std::swap(n1, n2);
        area = -area;
    }
    if (std::fabs(area) < 0.0f) return;

    QVector3D lightDir = (light.getPosition() - p0).normalized();
    float ambientIntensity = 0.5f;
    float intensity = std::max(is_surface ? -QVector3D::dotProduct(n0.normalized(), lightDir) : 0, QVector3D::dotProduct(n0.normalized(), lightDir));
    intensity += ambientIntensity;

    QColor shadedColor = QColor(
        std::min(255, int(color.red() * intensity)),
        std::min(255, int(color.green() * intensity)),
        std::min(255, int(color.blue() * intensity)),
        color.alpha()
        );

    uint32_t c = qRgba(shadedColor.red(), shadedColor.green(), shadedColor.blue(), shadedColor.alpha());

    int minx = std::min({ s0.x(), s1.x(), s2.x() });
    int maxx = std::max({ s0.x(), s1.x(), s2.x() });
    int miny = std::min({ s0.y(), s1.y(), s2.y() });
    int maxy = std::max({ s0.y(), s1.y(), s2.y() });

    if (minx < 0) minx = 0;
    if (miny < 0) miny = 0;
    if (maxx >= m_width) maxx = m_width - 1;
    if (maxy >= m_height) maxy = m_height - 1;

    if (minx >= m_width) return;
    if (miny >= m_height) return;
    if (maxx < 0) return;
    if (maxy < 0) return;
    if (minx == maxx) return;
    if (miny == maxy) return;

    for (int y = miny; y <= maxy; ++y) {
        uint32_t* row = m_pixels + y * m_width;
        float* zrow = m_zbuffer.data() + y * m_width;
        float* zrow_shadows = m_shadowMap.data() + y * m_width;
        for (int x = minx; x <= maxx; ++x) {
            QPoint p(x, y);
            float w0 = (float)edgeFunction(s1, s2, p);
            float w1 = (float)edgeFunction(s2, s0, p);
            float w2 = (float)edgeFunction(s0, s1, p);

            // if (zrow_shadows[x] != std::numeric_limits<float>::max())
            //     row[x] = qRgba(0, 255, 0, 255);

            if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                w0 /= area;
                w1 /= area;
                w2 /= area;

                float z = w0 * tp0.z() + w1 * tp1.z() + w2 * tp2.z();

                int index = x;
                if (z < zrow[index]) {
                    zrow[index] = z;


                        if (z < zrow_shadows[index])
                            row[index] = c;
                        else
                            row[index] = qRgba(255, 0, 0, 255);

                }
            }
        }
    }
}
