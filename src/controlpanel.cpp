#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QSpacerItem>
#include "controlpanel.h"

#define DEFAULT_COLOR_CIRCLE_W 100
#define DEFAULT_COLOR_CIRCLE_H 20
#define DEFAULT_CIRCLE_D 15
#define DEFAULT_ELLIPCE_OFFSET 3

#define DEFAULT_CONTROL_PANEL_W 800
#define DEFAULT_CONTROL_PANEL_H 600


ColorCircle::ColorCircle(const QColor& color, const QString& label, QWidget* parent)
    : QWidget(parent), color(color), label(label) {
    setFixedSize(DEFAULT_COLOR_CIRCLE_W, DEFAULT_COLOR_CIRCLE_H);
    setStyleSheet("background-color:transparent;");
}

void ColorCircle::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setBrush(color);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(0, 0, DEFAULT_CIRCLE_D, DEFAULT_CIRCLE_D);
    painter.setPen(Qt::white);
    painter.drawText(DEFAULT_CIRCLE_D * 2, DEFAULT_CIRCLE_D, label);
}

void ColorDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const {
    QColor color = index.data(Qt::UserRole).value<QColor>();
    QString label = index.data(Qt::DisplayRole).toString();

    painter->fillRect(option.rect, option.state & QStyle::State_Selected ? option.palette.highlight() : option.palette.window());

    painter->setBrush(color);
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(option.rect.x() + DEFAULT_ELLIPCE_OFFSET, option.rect.y() + DEFAULT_ELLIPCE_OFFSET, DEFAULT_CIRCLE_D, DEFAULT_CIRCLE_D);

    painter->setPen(Qt::white);
    painter->drawText(option.rect.x() + DEFAULT_CIRCLE_D + DEFAULT_ELLIPCE_OFFSET * 2, option.rect.y() + DEFAULT_CIRCLE_D, label);
}

QSize ColorDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const {
    return QSize(DEFAULT_COLOR_CIRCLE_W, DEFAULT_COLOR_CIRCLE_H);
}

#define WAVE_SPEED_COEFF 100.0f
#define WAVE_SPACING_COEFF 100.0f

ControlDialog::ControlDialog(Camera* cam, Light* light, WaveSurface* wave, Model* model, const QColor& initialWaterColor, const QColor& initialShipColor, QWidget* parent)
    : QDialog(parent), cam(cam), light(light), wave(wave), model(model), waterColor(initialWaterColor), shipColor(initialShipColor) {
    setWindowTitle("Control Panel");
    setFixedSize(DEFAULT_CONTROL_PANEL_W, DEFAULT_CONTROL_PANEL_H);

    QGridLayout* layout = new QGridLayout(this);
    for (int i = 0; i < 8; ++i) {
        layout->setColumnStretch(i, 1);
    }

    layout->setContentsMargins(10, 10, 10, 10);
    layout->setHorizontalSpacing(10);
    layout->setVerticalSpacing(10);
    layout->setRowMinimumHeight(8, 15);
    layout->setRowMinimumHeight(30, 15);

    layout->addWidget(new QLabel("Camera Position (X, Y, Z):"), 0, 0, 1, 4);

    camXSlider = createSlider(layout, 1, 0);
    camYSlider = createSlider(layout, 2, 0);
    camZSlider = createSlider(layout, 3, 0);

    camXSlider->setValue(cam->getEye().x());
    camYSlider->setValue(cam->getEye().y());
    camZSlider->setValue(cam->getEye().z());

    layout->addWidget(new QLabel("Light Position (X, Y, Z):"), 0, 4, 1, 3);

    lightXSlider = createSlider(layout, 1, 4);
    lightYSlider = createSlider(layout, 2, 4);
    lightZSlider = createSlider(layout, 3, 4);

    lightXSlider->setValue(light->getPosition().x());
    lightYSlider->setValue(light->getPosition().y());
    lightZSlider->setValue(light->getPosition().z());

    layout->addWidget(new QLabel("Select Water Color:"), 4, 0, 1, 3);
    colorComboBox = new QComboBox(this);
    colorComboBox->setItemDelegate(new ColorDelegate(colorComboBox));

    QList<QColor> waterColors = {Qt::darkBlue, QColor(0, 128, 255), QColor(173, 216, 230), QColor(0, 191, 255), QColor(70, 130, 180)};
    QStringList waterColorNames = {"Dark Blue", "Sky Blue", "Light Blue", "Deep Sky Blue", "Steel Blue"};

    for (int i = 0; i < waterColors.size(); ++i) {
        colorComboBox->addItem(QIcon(), waterColorNames[i]);
        colorComboBox->setItemData(colorComboBox->count() - 1, QVariant::fromValue(waterColors[i]), Qt::UserRole);
    }

    int index_W = waterColors.indexOf(waterColor);
    if (index_W != -1) {
        colorComboBox->setCurrentIndex(index_W);
    }

    layout->addWidget(colorComboBox, 5, 0, 1, 3);

    layout->addWidget(new QLabel("Select Ship Color:"), 4, 4, 1, 3);
    shipColorComboBox = new QComboBox(this);
    shipColorComboBox->setItemDelegate(new ColorDelegate(shipColorComboBox));

    QList<QColor> shipColors = {Qt::darkBlue, Qt::darkRed, Qt::gray, QColor(139, 69, 19), Qt::darkGray};
    QStringList shipColorNames = {"Dark Blue", "Dark Red", "Gray", "Saddle Brown", "Dark Gray"};


    for (int i = 0; i < shipColors.size(); ++i) {
        shipColorComboBox->addItem(QIcon(), shipColorNames[i]);
        shipColorComboBox->setItemData(shipColorComboBox->count() - 1, QVariant::fromValue(shipColors[i]), Qt::UserRole);
    }

    int index_s = shipColors.indexOf(shipColor);
    if (index_s != -1) {
        shipColorComboBox->setCurrentIndex(index_s);
    }

    layout->addWidget(shipColorComboBox, 5, 4, 1, 3);

    layout->addWidget(new QLabel("Waves Speed:"), 6, 0, 1, 3);
    speedSlider = createSlider(layout, 7, 0);
    speedSlider->setRange(1, 100);
    speedSlider->setValue(wave->getSpeed() * WAVE_SPEED_COEFF);

    layout->addWidget(new QLabel("Wave Detail:"), 6, 4, 1, 3);
    spacingSlider = createSlider(layout, 7, 4);
    spacingSlider->setRange(1, 100);
    spacingSlider->setValue(wave->getSpacing() * WAVE_SPACING_COEFF);

    for (int i = 0; i < 4; ++i) {
        QLabel *label = new QLabel(QString("Wave %1").arg(i + 1));
        label->setStyleSheet("font-weight: bold;");
        label->setAlignment(Qt::AlignCenter);
        layout->addWidget(label, 10, i * 2, 1, 3);
    }


    for (int i = 0; i < 4; ++i) {
        layout->addWidget(new QLabel("Wave Amplitude:"), 20, i * 2, 1, 3);
        amplitudeLineEdits[i] = createLineEdit(layout, 21, i * 2);
        amplitudeLineEdits[i]->setText(QString::number(wave->getAmplitude(i)));
        connect(amplitudeLineEdits[i], &QLineEdit::editingFinished, [this, wave, i]() {
            bool ok;
            float amplitude = amplitudeLineEdits[i]->text().toFloat(&ok);
            if (ok) {
                wave->setAmplitude(amplitude, i);
            }
        });
    }

    for (int i = 0; i < 4; ++i) {
        layout->addWidget(new QLabel("Wave k"), 22, i * 2, 1, 3);
        kLineEdits[i] = createLineEdit(layout, 23, i * 2);
        kLineEdits[i]->setText(QString::number(wave->getK(i)));
        connect(kLineEdits[i], &QLineEdit::editingFinished, [this, wave, i]() {
            bool ok;
            float kValue = kLineEdits[i]->text().toFloat(&ok);
            if (ok) {
                wave->setK(kValue, i);
            }
        });
    }

    for (int i = 0; i < 4; ++i) {
        layout->addWidget(new QLabel("Wave w"), 24, i * 2, 1, 3);
        wLineEdits[i] = createLineEdit(layout, 25, i * 2);
        wLineEdits[i]->setText(QString::number(wave->getW(i)));
        connect(wLineEdits[i], &QLineEdit::editingFinished, [this, wave, i]() {
            bool ok;
            float wValue = wLineEdits[i]->text().toFloat(&ok);
            if (ok) {
                wave->setW(wValue, i);
            }
        });
    }

    for (int i = 0; i < 4; ++i) {
        layout->addWidget(new QLabel("Wave Direction X"), 26, i * 2, 1, 3);
        dirXLineEdits[i] = createLineEdit(layout, 27, i * 2);
        dirXLineEdits[i]->setText(QString::number(wave->getDirX(i)));
        connect(dirXLineEdits[i], &QLineEdit::editingFinished, [this, wave, i]() {
            bool ok;
            float dirXValue = dirXLineEdits[i]->text().toFloat(&ok);
            if (ok) {
                wave->setDirX(dirXValue, i);
            }
        });
    }

    for (int i = 0; i < 4; ++i) {
        layout->addWidget(new QLabel("Wave Direction Z"), 28, i * 2, 1, 3);
        dirZLineEdits[i] = createLineEdit(layout, 29, i * 2);
        dirZLineEdits[i]->setText(QString::number(wave->getDirZ(i)));
        connect(dirZLineEdits[i], &QLineEdit::editingFinished, [this, wave, i]() {
            bool ok;
            float dirZValue = dirZLineEdits[i]->text().toFloat(&ok);
            if (ok) {
                wave->setDirZ(dirZValue, i);
            }
        });
    }

    layout->addWidget(new QLabel("Ship mass:"), 31, 0, 1, 1);
    massLineEdit = createLineEdit(layout, 32, 0);
    massLineEdit->setText(QString::number(model->m_mass));
    connect(massLineEdit, &QLineEdit::editingFinished, [this, model]() {
        bool ok;
        float mass = massLineEdit->text().toFloat(&ok);
        if (ok) {
            model->m_mass = mass;
        }
    });

    layout->addWidget(new QLabel("KB:"), 31, 2, 1, 1);
    kbLineEdit = createLineEdit(layout, 32, 2);
    kbLineEdit->setText(QString::number(model->m_kb));
    connect(kbLineEdit, &QLineEdit::editingFinished, [this, model]() {
        bool ok;
        float kb = kbLineEdit->text().toFloat(&ok);
        if (ok) {
            model->m_w = 0;
            model->m_pitch = 0;
            model->m_v = 0;

            model->m_kb = kb;
        }
    });

    layout->addWidget(new QLabel("KA:"), 31, 4, 1, 3);
    kaLineEdit = createLineEdit(layout, 32, 4);
    kaLineEdit->setText(QString::number(model->m_ka));
    connect(kaLineEdit, &QLineEdit::editingFinished, [this, model]() {
        bool ok;
        float ka = kaLineEdit->text().toFloat(&ok);
        if (ok) {
            model->m_w = 0;
            model->m_pitch = 0;
            model->m_v = 0;

            model->m_ka = ka;
        }
    });

    layout->addWidget(new QLabel("Offset:"), 31, 6, 1, 3);
    offsetLineEdit = createLineEdit(layout, 32, 6);
    offsetLineEdit->setText(QString::number(model->m_ka));
    connect(offsetLineEdit, &QLineEdit::editingFinished, [this, model]() {
        bool ok;
        float offset = offsetLineEdit->text().toFloat(&ok);
        if (ok) {
            model->m_w = 0;
            model->m_pitch = 0;
            model->m_v = 0;

            model->m_yoffset = offset;
        }
    });

    connect(camXSlider, &QSlider::valueChanged, this, &ControlDialog::updateCamera);
    connect(camYSlider, &QSlider::valueChanged, this, &ControlDialog::updateCamera);
    connect(camZSlider, &QSlider::valueChanged, this, &ControlDialog::updateCamera);
    connect(lightXSlider, &QSlider::valueChanged, this, &ControlDialog::updateLight);
    connect(lightYSlider, &QSlider::valueChanged, this, &ControlDialog::updateLight);
    connect(lightZSlider, &QSlider::valueChanged, this, &ControlDialog::updateLight);
    connect(speedSlider, &QSlider::valueChanged, this, &ControlDialog::updateWaveSpeed);
    connect(spacingSlider, &QSlider::valueChanged, this, &ControlDialog::updateWaveSpacing);

    connect(colorComboBox, &QComboBox::currentIndexChanged, this, &ControlDialog::updateWaterColor);
    connect(shipColorComboBox, &QComboBox::currentIndexChanged, this, &ControlDialog::updateShipColor);
}

void ControlDialog::updateWaterColor() {
    waterColor = colorComboBox->currentData().value<QColor>();
    emit waterColorChanged(waterColor);
}

void ControlDialog::updateShipColor() {
    shipColor = shipColorComboBox->currentData().value<QColor>();
    emit shipColorChanged(shipColor);
}

void ControlDialog::updateWaveSpeed() {
    float speed = speedSlider->value() / WAVE_SPEED_COEFF;
    wave->setSpeed(speed);
    emit waveSpeedChanged(speed);
}

void ControlDialog::updateWaveSpacing() {
    float spacing = spacingSlider->value() / WAVE_SPACING_COEFF;
    wave->setSpacing(spacing);
    emit waveSpacingChanged(spacing);
}

void ControlDialog::updateCamera() {
    cam->setEye(QVector3D(camXSlider->value(), camYSlider->value(), camZSlider->value()));
    repaint();
}

void ControlDialog::updateLight() {
    light->setPosition(QVector3D(lightXSlider->value(), lightYSlider->value(), lightZSlider->value()));
    repaint();
}

QSlider* ControlDialog::createSlider(QGridLayout* layout, int row, int col) {
    QSlider* slider = new QSlider(Qt::Horizontal, this);
    slider->setRange(-100, 100);
    layout->addWidget(slider, row, col, 1, 2);

    QLabel* valueLabel = new QLabel("0", this);
    layout->addWidget(valueLabel, row, col + 2);

    connect(slider, &QSlider::valueChanged, [valueLabel](int value) {
        valueLabel->setText(QString::number(value));
    });

    return slider;
}

QLineEdit* ControlDialog::createLineEdit(QGridLayout* layout, int row, int col) {
    QLineEdit* lineEdit = new QLineEdit(this);
    layout->addWidget(lineEdit, row, col, 1, 2);
    return lineEdit;
}
