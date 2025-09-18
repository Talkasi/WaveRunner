#ifndef MODEL_H
#define MODEL_H
#include <QVector3D>
#include <QColor>

#define N_FACE_VERTEXES 3

class Model {
public:
    struct Vertex {
        QVector3D position;
        QVector3D normal;
    };

    struct Face {
        std::array<int, N_FACE_VERTEXES> indices;
        QColor color;
    };

    void loadFromFile(const std::string& filename);

    const std::vector<Vertex>& vertices() const { return m_vertices; }
    const std::vector<Face>& faces() const { return m_faces; }

    Vertex m_min_bound;
    Vertex m_max_bound;

    float m_pitch = 0; // Угол поворота
    float m_w = 0; // Угловая скорость
    float m_v = 0;
    float m_dy = 0;
    float m_yoffset = 1.2;
    float m_mass = 4500;

    float m_kb = 1;
    float m_ka = 0.3;

private:
    std::vector<Vertex> m_vertices;
    std::vector<QVector3D> m_normals;
    std::vector<QVector2D> m_texCoords;
    std::vector<Face> m_faces;
};

#endif // MODEL_H
