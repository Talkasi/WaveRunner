#include "model.h"
#include <fstream>
#include <iostream>
#include "exceptions.h"

#define STL_HEADER_SIZE 80

void Model::loadFromFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        throw OpenFileException();
    }

    char header[STL_HEADER_SIZE];
    file.read(header, STL_HEADER_SIZE);

    uint32_t numTriangles;
    file.read(reinterpret_cast<char*>(&numTriangles), sizeof(numTriangles));

    m_vertices.clear();
    m_faces.clear();

    for (uint32_t i = 0; i < numTriangles; ++i) {
        QVector3D normal;
        file.read(reinterpret_cast<char*>(&normal), sizeof(normal));

        std::array<QVector3D, N_FACE_VERTEXES> vertices;
        for (int j = 0; j < N_FACE_VERTEXES; ++j) {
            file.read(reinterpret_cast<char*>(&vertices[j]), sizeof(QVector3D));
        }

        uint16_t attribute;
        file.read(reinterpret_cast<char*>(&attribute), sizeof(attribute));

        int startIndex = m_vertices.size();
        for (const auto& vertex : vertices) {
            m_vertices.push_back({vertex, normal});
        }
        m_faces.push_back({{startIndex, startIndex + 1, startIndex + 2}});
    }

    float minx = m_vertices[0].position.x(), maxx = m_vertices[0].position.x();
    float miny = m_vertices[0].position.y(), maxy = m_vertices[0].position.y();
    float minz = m_vertices[0].position.z(), maxz = m_vertices[0].position.z();
    for (int i = 0; i < m_vertices.size(); ++i) {
        if (m_vertices[i].position.x() < minx)
            minx = m_vertices[i].position.x();
        if (m_vertices[i].position.y() < miny)
            miny = m_vertices[i].position.y();
        if (m_vertices[i].position.z() < minz)
            minz = m_vertices[i].position.z();
        if (m_vertices[i].position.x() > maxx)
            maxx = m_vertices[i].position.x();
        if (m_vertices[i].position.y() > maxy)
            maxy = m_vertices[i].position.y();
        if (m_vertices[i].position.z() > maxz)
            maxz = m_vertices[i].position.z();
    }

    m_min_bound.position = {minx, miny, minz};
    m_max_bound.position = {maxx, maxy, maxz};
}
