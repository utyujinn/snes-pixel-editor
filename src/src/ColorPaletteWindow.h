#ifndef COLORPALETTEWINDOW_H
#define COLORPALETTEWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QGridLayout>
#include <QColor>
#include <QResizeEvent>
#include <QPushButton>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QWheelEvent>
#include <QScrollArea>
#include <QComboBox>
#include <QTimer>
#include "DrawingCanvas.h"
#include "DrawingTools.h"
#include "ColorFileManager.h"
#include "PaletteManager.h"
#include "InputManager.h"
#include "LargeCanvasViewer.h"

class ColorPaletteWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit ColorPaletteWindow(QWidget *parent = nullptr);

private slots:
    void saveTileData();
    void loadTileData();
    void saveSNESPalette();
    void loadSNESPalette();
    void setDrawingModeNormal();
    void setDrawingModeLine();
    void setDrawingModeCircle();
    void setDrawingModeRectangle();
    void setDrawingModeFloodFill();
    void setDrawingModeStamp();
    void copyGrid();
    void cutGrid();
    void pasteGrid();
    void undo();
    void redo();
    void flipHorizontal();
    void flipVertical();
    void rotateClockwise();
    void rotateCounterClockwise();
    void shiftUp();
    void shiftDown();
    void shiftLeft();
    void shiftRight();
    void onPaletteColorSelected(int paletteRow, int colorIndex);
    void onPaletteChanged(const std::vector<std::vector<QColor>>& palettes);

protected:
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    int getCurrentPaletteIndex() const;
    void updateCursorDisplay();
    void moveCursor(int dRow, int dCol);
    void paintCurrentCell();
    void moveLargeCanvasSelection(int dRow, int dCol);
    void getGridCellFromPosition(const QPoint &pos, int &row, int &col);
    void getLargeCellFromPosition(const QPoint &pos, int &row, int &col);
    void updateLargeCanvasView();
    void selectLargeCanvasRegion(int startRow, int startCol);
    void paintLargeCanvas(QPaintEvent *event);
    void syncToLargeCanvas(int smallRow, int smallCol, int colorIndex);
    void syncFromLargeCanvas(int largeRow, int largeCol);
    void updateLargeCanvasDisplay();
    bool changeGridSize(int newSize);
    bool changeLargeCanvasHeight(int newHeight);
    void saveUndoState();
    void pushUndoState(const std::vector<std::vector<int>>& canvasState);
    void updateStatusDisplay();
    void setStatusMessage(const QString& message);
    
    // 右側の小さなキャンバス（可変サイズ）
    DrawingCanvas *m_drawingCanvas;
    
    // 左側の大きなキャンバス（128×可変高さ）
    LargeCanvasViewer *m_largeCanvasViewer;
    
    // パレット管理
    PaletteManager *m_paletteManager;
    
    // 入力管理
    InputManager *m_inputManager;
    
    // UI要素
    QComboBox *m_canvasHeightCombo;
    QLabel *m_statusLabel;
    QString m_currentStatusMessage;  // 一時的な状況メッセージ
    QTimer *m_statusTimer;  // ステータスメッセージ自動クリア用タイマー
    
    QColor m_currentColor;
    int m_currentColorIndex = 0;  // 現在選択されているパレットインデックス
    int m_currentPaletteRow = 0;  // 現在選択されているパレット行
    int m_cursorRow = 0;  // カーソルの現在の行
    int m_cursorCol = 0;  // カーソルの現在の列
    bool m_isLargeCanvasDragging = false;  // 大きなキャンバスでのドラッグ中かどうか
    bool m_spacePressed = false;  // スペースキーが押されているかどうか
    
    // 大きなキャンバスの選択領域
    int m_selectedLargeRow = 0;  // 選択中領域の開始行
    int m_selectedLargeCol = 0;  // 選択中領域の開始列
    
    // 一時的な互換性のための変数（リファクタリング中）
    std::vector<std::vector<int>> m_gridColorIndices;  // 右側キャンバスの色インデックス（DrawingCanvasに移行予定）
    std::vector<std::vector<int>> m_largeColorIndices; // 大きなキャンバスの色インデックス（LargeCanvasViewerに移行予定）
    
    // 可変グリッドサイズ
    int m_currentGridSize = 16;  // 現在のグリッドサイズ（8, 16, 32, 64, 128）
    
    // 大きなキャンバスの可変サイズ
    int m_largeCanvasHeight = 128;  // 現在の高さ（64, 128, 192, ..., 2048）
    static constexpr int LARGE_WIDTH = 128;   // 固定幅
    static constexpr int DISPLAY_HEIGHT = 128; // 表示する最大高さ
    static constexpr int CELL_SIZE = 4;       // セルサイズ
    static constexpr int GRID_LINE_THIN = 1;  // 細い線の太さ
    static constexpr int GRID_LINE_THICK = 2; // 太い線の太さ
    
    // 16個のパレット（各パレットに16色）
    std::vector<std::vector<QColor>> m_allPalettes;  // [paletteIndex][colorIndex]
    int m_currentPaletteIndex = 0;  // 現在選択されているパレット番号（0-15）
    
    // クリップボード機能
    std::vector<std::vector<int>> m_clipboardData;  // コピーしたグリッドデータ
    bool m_hasClipboardData = false;  // クリップボードにデータがあるかどうか
    
    // Undo/Redo機能
    std::vector<std::vector<std::vector<int>>> m_undoStack;  // Undoスタック
    std::vector<std::vector<std::vector<int>>> m_redoStack;  // Redoスタック
    static constexpr int MAX_UNDO_STEPS = 50;  // 最大Undo回数
};

#endif // COLORPALETTEWINDOW_H
