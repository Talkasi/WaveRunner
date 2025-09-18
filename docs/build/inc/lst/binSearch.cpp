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

static bool isInShadow(const QVector3D& point, const QVector3D& lightPos, const std::vector<Model::Vertex>& vertices, const std::vector<Model::Face>& faces, int currentFaceIndex) {
    QVector3D lightDir = (lightPos - point).normalized();
    for (size_t i = 0; i < faces.size(); ++i) {
        if (i == currentFaceIndex) break;

        const QVector3D& v0 = vertices[faces[i].indices[0]].position;
        const QVector3D& v1 = vertices[faces[i].indices[1]].position;
        const QVector3D& v2 = vertices[faces[i].indices[2]].position;

        if (rayIntersectsTriangle(point, lightDir, v0, v1, v2)) {
            return true;
        }
    }
    return false;
}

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
