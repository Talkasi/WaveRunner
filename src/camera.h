#ifndef CAMERA_H
#define CAMERA_H
#include <QVector3D>
#include <QMatrix4x4>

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

#endif // CAMERA_H
