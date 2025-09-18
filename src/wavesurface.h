#ifndef WAVESURFACE_H
#define WAVESURFACE_H
#include <QVector3D>

class WaveSurface {
public:
    WaveSurface(int width, int height, float spacing);

    struct WaveVertex {
        QVector3D pos;
        QVector3D normal;
    };

    std::vector<WaveVertex> getTriangles();

    //float getAmplitude(int i) const {return m_a[i];}
    float getSpeed() const {return m_speed;}
    float getSpacing() const {return m_spacing;}

    //void setAmplitude(float newA, int i) {m_a[i] = newA;}
    void setSpeed(float newSpeed) {m_speed = newSpeed;}
    void setSpacing(float newSpacing) {m_spacing = newSpacing;}

    void update(float dt);

    float getWaveHeight(float x, float z) const;
    float m_time;

    float getAmplitude(int i) const { return m_a[i]; }
    float getK(int i) const { return k[i]; }
    float getW(int i) const { return w[i]; }
    float getDirX(int i) const { return dirX[i]; }
    float getDirZ(int i) const { return dirZ[i]; }

    void setAmplitude(float newA, int i) { m_a[i] = newA; }
    void setK(float newK, int i) { k[i] = newK; }
    void setW(float newW, int i) { w[i] = newW; }
    void setDirX(float newDirX, int i) { dirX[i] = newDirX; }
    void setDirZ(float newDirZ, int i) { dirZ[i] = newDirZ; }

private:
    QVector3D vertexPos(int x, int z, int numVerticesX, int numVerticesZ) const;
    void addTriangle(std::vector<WaveVertex>& verts, const QVector3D& a, const QVector3D& b, const QVector3D& c);

    int m_width;
    int m_height;
    float m_spacing;
    //float m_a;
    float m_speed;

    float m_a[4] = {0.3f, 0.2f, 0.05f, 0.1f};
    float k[4] = {0.4f, 1.0f, 2.0f, 3.0f};
    float w[4] = {2.0f, 4.0f, 6.0f, 8.0f};

    float dirX[4] = {1.0f, 0.707f, -1.0f, -0.707f};
    float dirZ[4] = {0.0f, 0.707f, 0.0f, -0.707f};
};

#endif // WAVESURFACE_H
