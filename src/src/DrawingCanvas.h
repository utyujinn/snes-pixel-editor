#ifndef DRAWINGCANVAS_H
#define DRAWINGCANVAS_H

#include "DrawingTools.h"
#include <QWidget>
#include <QGridLayout>
#include <QLabel>
#include <QColor>
#include <QMouseEvent>
#include <vector>

class DrawingCanvas : public QWidget
{
    Q_OBJECT

public:
    explicit DrawingCanvas(QWidget *parent = nullptr);
    
    void setGridSize(int newSize);
    void setCurrentColorIndex(int colorIndex);
    void setCurrentPaletteRow(int paletteRow);
    void setPalettes(const std::vector<std::vector<QColor>>& palettes);
    void setDrawingMode(DrawingTools::DrawingMode mode);
    void setColorIndices(const std::vector<std::vector<int>>& colorIndices);
    
    int getGridSize() const { return m_currentGridSize; }
    const std::vector<std::vector<int>>& getColorIndices() const { return m_gridColorIndices; }
    DrawingTools::DrawingMode getDrawingMode() const { return m_drawingMode; }
    void handleSpaceKeyPress(int row, int col);
    bool isDrawingLine() const { return m_isDrawingLine; }
    void updateLineEndPoint(int row, int col);

signals:
    void cellChanged(int row, int col, int colorIndex);
    void drawingStarted();  // 描画開始時のシグナル
    void drawingCompleted();  // 描画完了時のシグナル
    void statusMessageChanged(const QString& message);  // ステータスメッセージ変更シグナル

public slots:
    void updateGridCell(int row, int col);
    void updateAllGridCells();
    void updateAllGridCells(bool forceFullUpdate);  // 強制全更新オプション付き
    void paintCell(int row, int col, int colorIndex);
    void syncFromLargeCanvas(const std::vector<std::vector<int>>& largeCanvasData, int startRow, int startCol);
    void setCursorPosition(int row, int col);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void recreateGrid();
    void createStampData();
    void pasteStampAt(int targetRow, int targetCol);
    void drawLineOnCanvas(int startRow, int startCol, int endRow, int endCol);
    void drawCircleOnCanvas(int centerRow, int centerCol, int endRow, int endCol);
    void drawRectangleOnCanvas(int startRow, int startCol, int endRow, int endCol);
    void floodFillOnCanvas(int startRow, int startCol, int newColorIndex);
    void getCellFromPosition(const QPoint &pos, int &row, int &col);
    int calculateCellSize() const;
    
    // UI要素
    std::vector<std::vector<QLabel*>> m_gridCells;
    QGridLayout *m_gridLayout;
    
    // データ
    std::vector<std::vector<int>> m_gridColorIndices;  // 各セルのパレットインデックス
    std::vector<std::vector<QColor>> m_allPalettes;
    
    // 描画状態
    int m_currentGridSize = 16;  // デフォルトを16x16に変更
    int m_currentColorIndex = 0;
    int m_currentPaletteRow = 0;
    DrawingTools::DrawingMode m_drawingMode = DrawingTools::Normal;
    
    // マウス操作
    bool m_isDragging = false;
    bool m_isDrawingLine = false;  // 直線・円描画中かどうか
    int m_lineStartRow = -1;       // 開始行（直線・円の中心）
    int m_lineStartCol = -1;       // 開始列（直線・円の中心）
    
    // スタンプモード用
    bool m_isSelectingStamp = false;      // スタンプ領域選択中
    bool m_isDraggingStamp = false;       // スタンプをドラッグ中
    int m_stampStartRow = -1;             // スタンプ選択開始行
    int m_stampStartCol = -1;             // スタンプ選択開始列
    int m_stampEndRow = -1;               // スタンプ選択終了行
    int m_stampEndCol = -1;               // スタンプ選択終了列
    std::vector<std::vector<int>> m_stampData;  // スタンプデータ
    
    int m_lineEndRow = -1;         // 終了行（直線・円の端点）
    int m_lineEndCol = -1;         // 終了列（直線・円の端点）
    
    // カーソル位置
    int m_cursorRow = 0;
    int m_cursorCol = 0;
    
    // プレビュー履歴（64x64以上での最適化用）
    std::vector<std::pair<int, int>> m_lastPreviewPixels;
    
    // スタンププレビュー用
    int m_stampPreviewRow = -1;
    int m_stampPreviewCol = -1;
};

#endif // DRAWINGCANVAS_H