#ifndef PALETTEMANAGER_H
#define PALETTEMANAGER_H

#include <QWidget>
#include <QScrollArea>
#include <QPushButton>
#include <QFrame>
#include <QColor>
#include <QPainter>
#include <vector>

// 16進数を表示するカスタムボタン
class ColorButton : public QPushButton
{
    Q_OBJECT

public:
    explicit ColorButton(int colorIndex, QWidget *parent = nullptr);
    void setColorIndex(int index);
    void setButtonColor(const QColor &color);
    void setSelected(bool selected);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_colorIndex;
    QColor m_buttonColor;
    bool m_isSelected;
};

class PaletteManager : public QWidget
{
    Q_OBJECT

public:
    explicit PaletteManager(QWidget *parent = nullptr);
    
    void setPalettes(const std::vector<std::vector<QColor>>& palettes);
    void setCurrentPaletteRow(int row);
    void setCurrentColorIndex(int index);
    
    int getCurrentPaletteRow() const { return m_currentPaletteRow; }
    int getCurrentColorIndex() const { return m_currentColorIndex; }
    const std::vector<std::vector<QColor>>& getPalettes() const { return m_allPalettes; }
    
    void updatePaletteDisplay();
    void navigatePalette(int dRow, int dCol);  // wasd移動用

protected:
    void keyPressEvent(QKeyEvent *event) override;

signals:
    void colorSelected(int paletteRow, int colorIndex);
    void paletteChanged(const std::vector<std::vector<QColor>>& palettes);

public slots:
    void onColorButtonClicked();
    void onColorButtonRightClicked(const QPoint &pos);
    void onColorButtonRightClicked(ColorButton *button);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    void createPaletteUI();
    void updateButtonColors();
    void updateFramePosition();
    
    // UI要素
    QScrollArea *m_paletteScrollArea;
    QWidget *m_paletteWidget;
    QFrame *m_selectedPaletteFrame;  // 選択中パレットの枠線
    std::vector<std::vector<ColorButton*>> m_colorButtons;  // 16x16のパレットボタン
    
    // データ
    std::vector<std::vector<QColor>> m_allPalettes;  // [paletteIndex][colorIndex]
    int m_currentPaletteRow = 0;  // 現在選択されているパレット行
    int m_currentColorIndex = 0;  // 現在選択されているパレットインデックス
    
    // UI設定
    static constexpr int PALETTE_WIDTH = 256;  // 小さいキャンバスと同じ幅（16*16ピクセル）
};

#endif // PALETTEMANAGER_H