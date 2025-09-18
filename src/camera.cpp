#include "camera.h"

#define VERTICAL_ANGLE 60
#define DEFAULT_NEAR 0.1
#define DEFAULT_FAR 200

QMatrix4x4 Camera::viewMatrix() const {
    QMatrix4x4 m;
    m.lookAt(m_eye, m_center, m_up);
    return m;
}

QMatrix4x4 Camera::projectionMatrix(float aspect) const {
    QMatrix4x4 p;
    p.perspective(VERTICAL_ANGLE, aspect, DEFAULT_NEAR, DEFAULT_FAR);
    return p;
}

void Camera::setEye(const QVector3D& newEye) {
    m_eye = newEye;

    QVector3D gaze = (m_center - m_eye).normalized();
    QVector3D default_up(DEFAULT_X_UP, DEFAULT_Y_UP, DEFAULT_Z_UP);
    if (std::fabs(QVector3D::dotProduct(gaze, default_up)) == 1) {
        default_up = QVector3D(1, 0, 0);
    }

    QVector3D right = QVector3D::crossProduct(gaze, default_up).normalized();
    m_up = QVector3D::crossProduct(right, gaze).normalized();
}
