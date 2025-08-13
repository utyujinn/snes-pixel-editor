#include "ColorEditDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QRegularExpressionValidator>
#include <QGroupBox>

ColorEditDialog::ColorEditDialog(const QColor &initialColor, QWidget *parent)
    : QDialog(parent), m_color(initialColor)
{
    setWindowTitle("Edit Color");
    setModal(true);
    resize(400, 300);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // 色の表示エリア
    m_colorDisplay = new QLabel();
    m_colorDisplay->setMinimumHeight(60);
    m_colorDisplay->setStyleSheet(QString("background-color: %1; border: 2px solid #333;").arg(m_color.name()));
    mainLayout->addWidget(m_colorDisplay);

    // RGBスライダーセクション
    QGroupBox *rgbGroup = new QGroupBox("RGB Values");
    QGridLayout *rgbLayout = new QGridLayout(rgbGroup);

    // Red
    QLabel *redTextLabel = new QLabel("Red:");
    m_redSlider = new QSlider(Qt::Horizontal);
    m_redSlider->setRange(0, 255);
    m_redSlider->setValue(m_color.red());
    m_redLabel = new QLabel(QString::number(m_color.red()));
    m_redLabel->setMinimumWidth(40);
    rgbLayout->addWidget(redTextLabel, 0, 0);
    rgbLayout->addWidget(m_redSlider, 0, 1);
    rgbLayout->addWidget(m_redLabel, 0, 2);

    // Green
    QLabel *greenTextLabel = new QLabel("Green:");
    m_greenSlider = new QSlider(Qt::Horizontal);
    m_greenSlider->setRange(0, 255);
    m_greenSlider->setValue(m_color.green());
    m_greenLabel = new QLabel(QString::number(m_color.green()));
    m_greenLabel->setMinimumWidth(40);
    rgbLayout->addWidget(greenTextLabel, 1, 0);
    rgbLayout->addWidget(m_greenSlider, 1, 1);
    rgbLayout->addWidget(m_greenLabel, 1, 2);

    // Blue
    QLabel *blueTextLabel = new QLabel("Blue:");
    m_blueSlider = new QSlider(Qt::Horizontal);
    m_blueSlider->setRange(0, 255);
    m_blueSlider->setValue(m_color.blue());
    m_blueLabel = new QLabel(QString::number(m_color.blue()));
    m_blueLabel->setMinimumWidth(40);
    rgbLayout->addWidget(blueTextLabel, 2, 0);
    rgbLayout->addWidget(m_blueSlider, 2, 1);
    rgbLayout->addWidget(m_blueLabel, 2, 2);

    mainLayout->addWidget(rgbGroup);

    // 16進数入力
    QHBoxLayout *hexLayout = new QHBoxLayout();
    QLabel *hexLabel = new QLabel("Hex Color:");
    m_hexEdit = new QLineEdit();
    m_hexEdit->setMaxLength(7);
    m_hexEdit->setText(m_color.name());
    
    // 16進数カラーコードの検証（#RRGGBB形式）
    QRegularExpressionValidator *validator = new QRegularExpressionValidator(
        QRegularExpression("^#[0-9A-Fa-f]{6}$"), this);
    m_hexEdit->setValidator(validator);
    
    hexLayout->addWidget(hexLabel);
    hexLayout->addWidget(m_hexEdit);
    hexLayout->addStretch();
    mainLayout->addLayout(hexLayout);

    // ボタン
    QDialogButtonBox *buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    mainLayout->addWidget(buttonBox);

    // シグナル接続
    connect(m_redSlider, &QSlider::valueChanged, this, &ColorEditDialog::onRgbSliderChanged);
    connect(m_greenSlider, &QSlider::valueChanged, this, &ColorEditDialog::onRgbSliderChanged);
    connect(m_blueSlider, &QSlider::valueChanged, this, &ColorEditDialog::onRgbSliderChanged);
    connect(m_hexEdit, &QLineEdit::textChanged, this, &ColorEditDialog::onHexTextChanged);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void ColorEditDialog::onRgbSliderChanged()
{
    int red = m_redSlider->value();
    int green = m_greenSlider->value();
    int blue = m_blueSlider->value();
    
    m_color.setRgb(red, green, blue);
    
    // ラベルを更新
    m_redLabel->setText(QString::number(red));
    m_greenLabel->setText(QString::number(green));
    m_blueLabel->setText(QString::number(blue));
    
    // 16進数表示を更新（プログラム的な変更なのでシグナルをブロック）
    m_hexEdit->blockSignals(true);
    m_hexEdit->setText(m_color.name());
    m_hexEdit->blockSignals(false);
    
    updateColorDisplay();
}

void ColorEditDialog::onHexTextChanged()
{
    QString hex = m_hexEdit->text();
    if (hex.length() == 7 && hex[0] == '#') {
        QColor newColor(hex);
        if (newColor.isValid()) {
            m_color = newColor;
            updateControls();
            updateColorDisplay();
        }
    }
}

void ColorEditDialog::updateControls()
{
    // スライダーを更新（プログラム的な変更なのでシグナルをブロック）
    m_redSlider->blockSignals(true);
    m_greenSlider->blockSignals(true);
    m_blueSlider->blockSignals(true);
    
    m_redSlider->setValue(m_color.red());
    m_greenSlider->setValue(m_color.green());
    m_blueSlider->setValue(m_color.blue());
    
    m_redSlider->blockSignals(false);
    m_greenSlider->blockSignals(false);
    m_blueSlider->blockSignals(false);
    
    // ラベルを更新
    m_redLabel->setText(QString::number(m_color.red()));
    m_greenLabel->setText(QString::number(m_color.green()));
    m_blueLabel->setText(QString::number(m_color.blue()));
}

void ColorEditDialog::updateColorDisplay()
{
    m_colorDisplay->setStyleSheet(
        QString("background-color: %1; border: 2px solid #333;").arg(m_color.name()));
}