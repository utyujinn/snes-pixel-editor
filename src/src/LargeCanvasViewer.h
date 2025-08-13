#ifndef LARGECANVASVIEWER_H
#define LARGECANVASVIEWER_H

#include <QWidget>
#include <QScrollArea>
#include <QColor>
#include <QPaintEvent>
#include <QMouseEvent>
#include <vector>

// 専用のキャンバス描画ウィジェット
class CanvasWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CanvasWidget(QWidget *parent = nullptr);
    
    void setCanvasData(const std::vector<std::vector<int>>* colorIndices,
                      const std::vector<std::vector<QColor>>* palettes,
                      int currentPaletteIndex,
                      int canvasHeight,
                      int selectedRow,
                      int selectedCol,
                      int gridSize);

signals:
    void canvasClicked(const QPoint &pos);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    const std::vector<std::vector<int>>* m_colorIndices = nullptr;
    const std::vector<std::vector<QColor>>* m_palettes = nullptr;
    int m_currentPaletteIndex = 0;
    int m_canvasHeight = 128;
    int m_selectedRow = 0;
    int m_selectedCol = 0;
    int m_gridSize = 32;
    
    static constexpr int LARGE_WIDTH = 128;
    static constexpr int CELL_SIZE = 4;
    static constexpr int GRID_LINE_THIN = 1;
    static constexpr int GRID_LINE_THICK = 1;  // 細い線と同じ幅で色で区別
};

class LargeCanvasViewer : public QWidget
{
    Q_OBJECT

public:
    explicit LargeCanvasViewer(QWidget *parent = nullptr);
    
    // 設定
    void setCanvasHeight(int height);
    void setPalettes(const std::vector<std::vector<QColor>>& palettes);
    void setCurrentPaletteIndex(int index) { m_currentPaletteIndex = index; update(); }
    void setGridSize(int size) { m_gridSize = size; updateDisplay(); }
    
    // データアクセス
    int getCanvasHeight() const { return m_canvasHeight; }
    const std::vector<std::vector<int>>& getColorIndices() const { return m_colorIndices; }
    void setColorIndices(const std::vector<std::vector<int>>& colorIndices);
    
    // 表示更新
    void updateView();
    void updateDisplay();
    void selectRegion(int startRow, int startCol);
    void syncFromSmallCanvas(int smallRow, int smallCol, int colorIndex, int gridSize);
    
    // 座標変換
    void getCellFromPosition(const QPoint &pos, int &row, int &col) const;
    
    // UI取得
    QScrollArea* getScrollArea() { return m_scrollArea; }
    QWidget* getCanvasWidget() { return m_canvasWidget; }
    
    // スクロール制御
    void ensureRegionVisible(int row, int col, int gridSize);

signals:
    void regionSelected(int row, int col);

protected:
    void paintEvent(QPaintEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    void initializeCanvas();
    void createCanvasWidget();
    
    // UI要素
    QScrollArea *m_scrollArea;
    CanvasWidget *m_canvasWidget;
    
    // キャンバスデータ
    std::vector<std::vector<int>> m_colorIndices;  // 各セルのパレットインデックス
    std::vector<std::vector<QColor>> m_allPalettes;
    int m_currentPaletteIndex = 0;
    
    // サイズ設定
    int m_canvasHeight = 128;
    int m_selectedRow = 0;
    int m_selectedCol = 0;
    int m_gridSize = 32;
    
    // 定数
    static constexpr int LARGE_WIDTH = 128;
    static constexpr int DISPLAY_HEIGHT = 128;
    static constexpr int CELL_SIZE = 4;
    static constexpr int GRID_LINE_THIN = 1;
    static constexpr int GRID_LINE_THICK = 1;  // 細い線と同じ幅で色で区別
};

#endif // LARGECANVASVIEWER_H