#include "LargeCanvasViewer.h"
#include <QPainter>
#include <QVBoxLayout>
#include <QPaintEvent>
#include <QScrollBar>

// CanvasWidget実装
CanvasWidget::CanvasWidget(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
}

void CanvasWidget::setCanvasData(const std::vector<std::vector<int>>* colorIndices,
                                const std::vector<std::vector<QColor>>* palettes,
                                int currentPaletteIndex,
                                int canvasHeight,
                                int selectedRow,
                                int selectedCol,
                                int gridSize) {
    m_colorIndices = colorIndices;
    m_palettes = palettes;
    m_currentPaletteIndex = currentPaletteIndex;
    m_canvasHeight = canvasHeight;
    m_selectedRow = selectedRow;
    m_selectedCol = selectedCol;
    m_gridSize = gridSize;
    update();
}

void CanvasWidget::paintEvent(QPaintEvent *event) {
    QPainter painter(this);
    
    // 背景を描画
    painter.fillRect(event->rect(), QColor(34, 34, 34));
    
    // データが設定されていない場合でもグリッド線は描画する
    bool hasData = (m_colorIndices && m_palettes);
    
    // セルを描画（データがある場合のみ）
    if (hasData) {
        for (int row = 0; row < m_canvasHeight; ++row) {
            for (int col = 0; col < LARGE_WIDTH; ++col) {
                // 一貫した座標計算
                int x = GRID_LINE_THICK + col * CELL_SIZE + (col / 8) * GRID_LINE_THIN + (col / 64) * GRID_LINE_THICK;
                int y = GRID_LINE_THICK + row * CELL_SIZE + (row / 8) * GRID_LINE_THIN + (row / 64) * GRID_LINE_THICK;
                
                QColor cellColor;
                int colorIndex = (*m_colorIndices)[row][col];
                if (colorIndex >= 0 && colorIndex < 16 && 
                    m_currentPaletteIndex < m_palettes->size() &&
                    colorIndex < (*m_palettes)[m_currentPaletteIndex].size()) {
                    cellColor = (*m_palettes)[m_currentPaletteIndex][colorIndex];
                } else {
                    cellColor = QColor(40, 40, 40); // 未設定色
                }
                
                painter.fillRect(x, y, CELL_SIZE, CELL_SIZE, cellColor);
            }
        }
    }
    
    // グリッド線を描画
    painter.setPen(QPen(Qt::white, 1));
    
    // 縦線（8マス単位、64マス単位は色で区別）
    for (int col = 8; col < LARGE_WIDTH; col += 8) {
        int x = GRID_LINE_THICK + col * CELL_SIZE + (col / 8) * GRID_LINE_THIN + (col / 64) * GRID_LINE_THICK;
        int lineWidth = 1;  // 幅は統一で1px
        QColor lineColor = (col % 64 == 0) ? QColor(120, 120, 120) : QColor(70, 70, 70);  // 64マス線は明るめ
        painter.fillRect(x, 0, lineWidth, height(), lineColor);
    }
    
    // 左端と右端にも64マス単位の線を引く（明るめ）
    painter.fillRect(0, 0, 1, height(), QColor(120, 120, 120)); // 左端
    if (LARGE_WIDTH % 64 == 0) { // 128は64の倍数なので右端にも線
        int rightX = GRID_LINE_THICK + LARGE_WIDTH * CELL_SIZE + (LARGE_WIDTH / 8) * GRID_LINE_THIN + (LARGE_WIDTH / 64) * GRID_LINE_THICK;
        painter.fillRect(rightX, 0, 1, height(), QColor(120, 120, 120)); // 右端
    }
    
    // 横線（8マス単位、64マス単位は色で区別）
    for (int row = 8; row < m_canvasHeight; row += 8) {
        int y = GRID_LINE_THICK + row * CELL_SIZE + (row / 8) * GRID_LINE_THIN + (row / 64) * GRID_LINE_THICK;
        int lineWidth = 1;  // 幅は統一で1px
        QColor lineColor = (row % 64 == 0) ? QColor(120, 120, 120) : QColor(70, 70, 70);  // 64マス線は明るめ
        painter.fillRect(0, y, width(), lineWidth, lineColor);
    }
    
    // 上端と下端にも64マス単位の線を引く（明るめ）
    painter.fillRect(0, 0, width(), 1, QColor(120, 120, 120)); // 上端
    if (m_canvasHeight % 64 == 0) { // 128は64の倍数なので下端にも線
        int bottomY = GRID_LINE_THICK + m_canvasHeight * CELL_SIZE + (m_canvasHeight / 8) * GRID_LINE_THIN + (m_canvasHeight / 64) * GRID_LINE_THICK;
        painter.fillRect(0, bottomY, width(), 1, QColor(120, 120, 120)); // 下端
    }
    
    // 選択領域を強調表示（赤い枠）- gridsizeに対応
    int regionStartRow = m_selectedRow;
    int regionStartCol = m_selectedCol;
    int regionSize = m_gridSize;  // gridsizeに合わせる
    
    // 選択領域の座標を計算
    int startX = GRID_LINE_THICK + regionStartCol * CELL_SIZE + (regionStartCol / 8) * GRID_LINE_THIN + (regionStartCol / 64) * GRID_LINE_THICK;
    int startY = GRID_LINE_THICK + regionStartRow * CELL_SIZE + (regionStartRow / 8) * GRID_LINE_THIN + (regionStartRow / 64) * GRID_LINE_THICK;
    
    int endCol = std::min(regionStartCol + regionSize, LARGE_WIDTH);
    int endRow = std::min(regionStartRow + regionSize, m_canvasHeight);
    
    int endX = GRID_LINE_THICK + endCol * CELL_SIZE + (endCol / 8) * GRID_LINE_THIN + (endCol / 64) * GRID_LINE_THICK;
    int endY = GRID_LINE_THICK + endRow * CELL_SIZE + (endRow / 8) * GRID_LINE_THIN + (endRow / 64) * GRID_LINE_THICK;
    
    int rectWidth = endX - startX;
    int rectHeight = endY - startY;
    
    // 赤い枠を描画（太い線）
    painter.setPen(QPen(Qt::red, 3));
    painter.drawRect(startX, startY, rectWidth, rectHeight);
}

void CanvasWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        emit canvasClicked(event->pos());
    }
}

LargeCanvasViewer::LargeCanvasViewer(QWidget *parent) : QWidget(parent) {
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    
    // スクロールエリアを作成
    m_scrollArea = new QScrollArea;
    m_scrollArea->setWidgetResizable(false);
    
    layout->addWidget(m_scrollArea);
    
    // 初期化（キャンバスウィジェット作成前）
    initializeCanvas();
    
    // キャンバスウィジェットを作成（データ初期化後）
    createCanvasWidget();
}

void LargeCanvasViewer::initializeCanvas() {
    // カラーインデックス配列を初期化（128×高さ）
    m_colorIndices.clear();
    m_colorIndices.resize(m_canvasHeight);
    for (int row = 0; row < m_canvasHeight; ++row) {
        m_colorIndices[row].resize(LARGE_WIDTH, 0);  // 0で初期化（パレットインデックス0）
    }
    
    // デバッグ用データを削除（正常な初期化のため）
}

void LargeCanvasViewer::createCanvasWidget() {
    m_canvasWidget = new CanvasWidget;
    
    // キャンバスサイズを計算（最後のグリッドライン含む）
    int totalWidth = GRID_LINE_THICK + LARGE_WIDTH * CELL_SIZE + (LARGE_WIDTH / 8) * GRID_LINE_THIN + 
                     (LARGE_WIDTH / 64) * GRID_LINE_THICK + GRID_LINE_THICK;
    int totalHeight = GRID_LINE_THICK + m_canvasHeight * CELL_SIZE + (m_canvasHeight / 8) * GRID_LINE_THIN + 
                      (m_canvasHeight / 64) * GRID_LINE_THICK + GRID_LINE_THICK;
    
    m_canvasWidget->setFixedSize(totalWidth, totalHeight);
    m_scrollArea->setWidget(m_canvasWidget);
    
    // データを設定
    m_canvasWidget->setCanvasData(&m_colorIndices, &m_allPalettes, m_currentPaletteIndex, 
                                 m_canvasHeight, m_selectedRow, m_selectedCol, m_gridSize);
    
    // マウスクリックイベントを転送
    connect(m_canvasWidget, &CanvasWidget::canvasClicked, this, [this](const QPoint &pos) {
        int row, col;
        getCellFromPosition(pos, row, col);
        if (row >= 0 && col >= 0) {
            // 8マス単位で領域選択
            int regionRow = (row / 8) * 8;
            int regionCol = (col / 8) * 8;
            selectRegion(regionRow, regionCol);
        }
    });
}

void LargeCanvasViewer::setCanvasHeight(int height) {
    if (height != m_canvasHeight) {
        m_canvasHeight = height;
        initializeCanvas();
        createCanvasWidget();
        updateDisplay();
    }
}

void LargeCanvasViewer::setPalettes(const std::vector<std::vector<QColor>>& palettes) {
    m_allPalettes = palettes;
    update();
}

void LargeCanvasViewer::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
}

bool LargeCanvasViewer::eventFilter(QObject *obj, QEvent *event) {
    // 新しいCanvasWidgetを使用するため、古いeventFilter処理は不要
    return QWidget::eventFilter(obj, event);
}

void LargeCanvasViewer::getCellFromPosition(const QPoint &pos, int &row, int &col) const {
    row = -1;
    col = -1;
    
    int x = pos.x();
    int y = pos.y();
    
    // グリッド線を考慮した座標計算（ペイント処理と一致させる）
    int currentX = GRID_LINE_THICK;  // 左端の太い線から開始
    for (int c = 0; c < LARGE_WIDTH; ++c) {
        if (x >= currentX && x < currentX + CELL_SIZE) {
            col = c;
            break;
        }
        currentX += CELL_SIZE;
        
        // 次のセルの前にグリッド線を追加
        if ((c + 1) % 8 == 0 && (c + 1) < LARGE_WIDTH) {
            currentX += ((c + 1) % 64 == 0) ? GRID_LINE_THICK : GRID_LINE_THIN;
        }
    }
    
    int currentY = GRID_LINE_THICK;  // 上端の太い線から開始
    for (int r = 0; r < m_canvasHeight; ++r) {
        if (y >= currentY && y < currentY + CELL_SIZE) {
            row = r;
            break;
        }
        currentY += CELL_SIZE;
        
        // 次のセルの前にグリッド線を追加
        if ((r + 1) % 8 == 0 && (r + 1) < m_canvasHeight) {
            currentY += ((r + 1) % 64 == 0) ? GRID_LINE_THICK : GRID_LINE_THIN;
        }
    }
}

void LargeCanvasViewer::selectRegion(int startRow, int startCol) {
    // 境界チェック
    if (startRow < 0 || startRow >= m_canvasHeight || 
        startCol < 0 || startCol >= LARGE_WIDTH) {
        return;
    }
    
    m_selectedRow = startRow;
    m_selectedCol = startCol;
    
    updateView();
    
    // 領域選択シグナルを発射
    emit regionSelected(startRow, startCol);
}

void LargeCanvasViewer::updateView() {
    // 視点追従は無効化、表示の更新のみ
    // 赤枠位置を更新するためにupdateDisplay()を呼ぶ
    updateDisplay();
}

void LargeCanvasViewer::updateDisplay() {
    if (m_canvasWidget) {
        m_canvasWidget->setCanvasData(&m_colorIndices, &m_allPalettes, m_currentPaletteIndex, 
                                     m_canvasHeight, m_selectedRow, m_selectedCol, m_gridSize);
    }
}

void LargeCanvasViewer::syncFromSmallCanvas(int smallRow, int smallCol, int colorIndex, int gridSize) {
    // 小さなキャンバスから大きなキャンバスへの同期
    // 選択領域内の対応する位置を更新
    int largeRow = m_selectedRow + smallRow;
    int largeCol = m_selectedCol + smallCol;
    
    // 境界チェック
    if (largeRow >= 0 && largeRow < m_canvasHeight && 
        largeCol >= 0 && largeCol < LARGE_WIDTH) {
        m_colorIndices[largeRow][largeCol] = colorIndex;
        updateDisplay();
    }
}

void LargeCanvasViewer::setColorIndices(const std::vector<std::vector<int>>& colorIndices) {
    m_colorIndices = colorIndices;
    
    // サイズが変更された場合は調整
    if (m_colorIndices.size() != m_canvasHeight) {
        m_colorIndices.resize(m_canvasHeight);
    }
    
    for (int row = 0; row < m_canvasHeight; ++row) {
        if (row < m_colorIndices.size()) {
            m_colorIndices[row].resize(LARGE_WIDTH, 0);
        } else {
            m_colorIndices[row] = std::vector<int>(LARGE_WIDTH, 0);
        }
    }
    
    updateDisplay();
}

void LargeCanvasViewer::ensureRegionVisible(int row, int col, int gridSize) {
    if (!m_scrollArea || !m_canvasWidget) return;
    
    // 選択領域の表示エリア（ピクセル単位）
    int regionTop = row * CELL_SIZE;
    int regionBottom = (row + gridSize) * CELL_SIZE;
    int regionLeft = col * CELL_SIZE;
    int regionRight = (col + gridSize) * CELL_SIZE;
    
    // 現在のスクロール位置と表示エリアサイズ
    QScrollBar *vScrollBar = m_scrollArea->verticalScrollBar();
    QScrollBar *hScrollBar = m_scrollArea->horizontalScrollBar();
    
    int viewportTop = vScrollBar->value();
    int viewportBottom = viewportTop + m_scrollArea->viewport()->height();
    int viewportLeft = hScrollBar->value();
    int viewportRight = viewportLeft + m_scrollArea->viewport()->width();
    
    // 必要に応じてスクロール
    if (regionTop < viewportTop) {
        vScrollBar->setValue(regionTop);
    } else if (regionBottom > viewportBottom) {
        vScrollBar->setValue(regionBottom - m_scrollArea->viewport()->height());
    }
    
    if (regionLeft < viewportLeft) {
        hScrollBar->setValue(regionLeft);
    } else if (regionRight > viewportRight) {
        hScrollBar->setValue(regionRight - m_scrollArea->viewport()->width());
    }
}
