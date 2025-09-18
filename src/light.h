#ifndef LIGHT_H
#define LIGHT_H
#include <QVector3D>
#include <QColor>
#include <QMatrix4x4>

#define DEFAULT_X_LIGHT 15
#define DEFAULT_Y_LIGHT 15
#define DEFAULT_Z_LIGHT 15

#define LIGHT_VERTICAL_ANGLE 60
#define LIGHT_DEFAULT_NEAR 0.1
#define LIGHT_DEFAULT_FAR 200

class Light {
public:
    Light() : position(QVector3D(DEFAULT_X_LIGHT, DEFAULT_Y_LIGHT, DEFAULT_Z_LIGHT)), color(qRgba(255, 255, 255, 255)), m_eye(DEFAULT_X_LIGHT, DEFAULT_Y_LIGHT, DEFAULT_Z_LIGHT), m_center(0, 0, 0), m_up(0, 1, 0)
    {
    }

    void setPosition(QVector3D newPosition) {position = newPosition; m_eye = {-newPosition.x(), -newPosition.y(), -newPosition.z()};}
    QVector3D getPosition() const {return position;}

    void setColor(QColor newColor) {color = newColor;};
    QColor getColor() const {return color;};

    QMatrix4x4 viewMatrix() const {
        QMatrix4x4 m;
        m.lookAt(m_eye, m_center, m_up);
        return m;
    }

    QMatrix4x4 projectionMatrix(float aspect) const {
        QMatrix4x4 p;
        p.perspective(LIGHT_VERTICAL_ANGLE, aspect, LIGHT_DEFAULT_NEAR, LIGHT_DEFAULT_FAR);
        return p;
    }

private:
    QVector3D position;
    QColor color;

    QVector3D m_eye;
    QVector3D m_center;
    QVector3D m_up;
};

#endif // LIGHT_H


/*

#define DEFAULT_X_EYE 10
#define DEFAULT_Y_EYE 10
#define DEFAULT_Z_EYE 10

#define DEFAULT_X_CENTER 0
#define DEFAULT_Y_CENTER 0
#define DEFAULT_Z_CENTER 0

#define DEFAULT_X_UP 0
#define DEFAULT_Y_UP 1
#define DEFAULT_Z_UP 0

class Camera {
public:
    Camera() :
        m_eye(QVector3D(DEFAULT_X_EYE, DEFAULT_Y_EYE, DEFAULT_Z_EYE)),
        m_center(QVector3D(DEFAULT_X_CENTER, DEFAULT_Y_CENTER, DEFAULT_Z_CENTER)),
        m_up( QVector3D(DEFAULT_X_UP, DEFAULT_Y_UP, DEFAULT_Z_UP))
    {
    }

    QMatrix4x4 viewMatrix() const;
    QMatrix4x4 projectionMatrix(float aspect) const;

    QVector3D getEye() const {return m_eye;}
    QVector3D getCenter() const {return m_center;}

    void setEye(const QVector3D& newEye);
    void setCenter(const QVector3D& newCenter) {m_center = newCenter;}

private:
    QVector3D m_eye;
    QVector3D m_center;
    QVector3D m_up;
};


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



*/
