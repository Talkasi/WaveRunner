#ifndef CONTROLPANEL_H
#define CONTROLPANEL_H
#include <QColor>
#include <QWidget>
#include <QDialog>
#include <QPainter>
#include <QComboBox>
#include <QGridLayout>
#include <QStyledItemDelegate>
#include "camera.h"
#include "light.h"
#include "model.h"
#include "wavesurface.h"


class ColorCircle : public QWidget {
public:
    ColorCircle(const QColor& color, const QString& label, QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent*) override;

private:
    QColor color;
    QString label;
};


class ColorDelegate : public QStyledItemDelegate {
public:
    ColorDelegate(QObject* parent = nullptr) : QStyledItemDelegate(parent) {}

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};


class ControlDialog : public QDialog {
    Q_OBJECT
public:
    ControlDialog(Camera* cam, Light* light, WaveSurface* wave, Model* model, const QColor& initialWaterColor, const QColor& initialShipColor, QWidget* parent = nullptr);

signals:
    void waterColorChanged(const QColor& color);
    void shipColorChanged(const QColor& color);
    void waveSpeedChanged(float speed);
    void waveSpacingChanged(float speed);

private slots:
    void updateWaterColor();
    void updateShipColor();
    void updateWaveSpeed();
    void updateWaveSpacing();

    void updateCamera();
    void updateLight();

private:
    QSlider* createSlider(QGridLayout* layout, int row,  int col);
    QLineEdit* createLineEdit(QGridLayout* layout, int row, int col);

    Camera* cam;
    Light* light;
    Model* model;
    WaveSurface* wave;

    bool showLightDisplay = false;
    bool showNormals = false;

    QColor waterColor;
    QColor shipColor;

    QSlider* camXSlider;
    QSlider* camYSlider;
    QSlider* camZSlider;

    QSlider* lightXSlider;
    QSlider* lightYSlider;
    QSlider* lightZSlider;

    QSlider* amplitudeSlider;
    QSlider* speedSlider;
    QSlider* spacingSlider;

    QComboBox* colorComboBox;
    QComboBox* shipColorComboBox;

    QLineEdit* amplitudeLineEdits[4];
    QLineEdit* kLineEdits[4];
    QLineEdit* wLineEdits[4];
    QLineEdit* dirXLineEdits[4];
    QLineEdit* dirZLineEdits[4];
    QLineEdit* massLineEdit;
    QLineEdit* kbLineEdit;
    QLineEdit* kaLineEdit;
    QLineEdit* offsetLineEdit;
};

#endif // CONTROLPANEL_H
