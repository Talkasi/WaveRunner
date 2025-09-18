#include "wavesurface.h"

WaveSurface::WaveSurface(int width, int height, float spacing)
    : m_width(width), m_height(height), m_spacing(spacing), m_time(0.0f), m_speed(1)
{
}

void WaveSurface::update(float dt) {
    m_time += dt * m_speed;
}

float WaveSurface::getWaveHeight(float x, float z) const {
    float waves = 0.0f;

    for (int i = 0; i < 4; ++i) {
        float s = dirX[i] * x + dirZ[i] * z;
        waves += m_a[i] * sinf(k[i] * s - w[i] * m_time);
    }

    return waves;
}

std::vector<WaveSurface::WaveVertex> WaveSurface::getTriangles() {
    std::vector<WaveVertex> verts;

    int numVerticesX = static_cast<int>(m_width / m_spacing) + 1;
    int numVerticesZ = static_cast<int>(m_height / m_spacing) + 1;

    verts.reserve((numVerticesX - 1) * (numVerticesZ - 1) * 6);

    for (int z = 0; z < numVerticesZ - 1; ++z) {
        for (int x = 0; x < numVerticesX - 1; ++x) {
            QVector3D p0 = vertexPos(x, z, numVerticesX, numVerticesZ);
            QVector3D p1 = vertexPos(x + 1, z, numVerticesX, numVerticesZ);
            QVector3D p2 = vertexPos(x, z + 1, numVerticesX, numVerticesZ);
            QVector3D p3 = vertexPos(x + 1, z + 1, numVerticesX, numVerticesZ);

            addTriangle(verts, p0, p1, p2);
            addTriangle(verts, p2, p1, p3);
        }
    }

    for (int i = 0; i < (int)verts.size(); i += 3) {
        QVector3D N = QVector3D::crossProduct(verts[i + 1].pos - verts[i].pos,
                                              verts[i + 2].pos - verts[i].pos);
        N.normalize();
        verts[i].normal = N;
        verts[i + 1].normal = N;
        verts[i + 2].normal = N;
    }

    return verts;
}

QVector3D WaveSurface::vertexPos(int x, int z, int numVerticesX, int numVerticesZ) const {
    float X = (x * m_spacing) - (m_width * 0.5f);
    float Y = getWaveHeight(X, (z * m_spacing) - (m_height * 0.5f));
    float Z = (z * m_spacing) - (m_height * 0.5f);
    return QVector3D(X, Y, Z);
}

void WaveSurface::addTriangle(std::vector<WaveVertex>& verts,
                              const QVector3D& a, const QVector3D& b, const QVector3D& c)
{
    WaveVertex va = { a, QVector3D(0, 1, 0) };
    WaveVertex vb = { b, QVector3D(0, 1, 0) };
    WaveVertex vc = { c, QVector3D(0, 1, 0) };
    verts.push_back(va);
    verts.push_back(vb);
    verts.push_back(vc);
}
