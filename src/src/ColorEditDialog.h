#ifndef COLOREDITDIALOG_H
#define COLOREDITDIALOG_H

#include <QDialog>
#include <QColor>
#include <QSlider>
#include <QLineEdit>
#include <QLabel>

class ColorEditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ColorEditDialog(const QColor &initialColor, QWidget *parent = nullptr);
    QColor getColor() const { return m_color; }

private slots:
    void onRgbSliderChanged();
    void onHexTextChanged();
    void updateColorDisplay();

private:
    void updateControls();
    
    QColor m_color;
    QSlider *m_redSlider;
    QSlider *m_greenSlider;
    QSlider *m_blueSlider;
    QLabel *m_redLabel;
    QLabel *m_greenLabel;
    QLabel *m_blueLabel;
    QLineEdit *m_hexEdit;
    QLabel *m_colorDisplay;
};

#endif // COLOREDITDIALOG_H