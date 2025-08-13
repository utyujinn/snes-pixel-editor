#include "DrawingCanvas.h"
#include <QMouseEvent>
#include <QEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QDebug>
#include <set>
#include <cmath>
#include <algorithm>

DrawingCanvas::DrawingCanvas(QWidget *parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    
    // マウストラッキングを有効化（ドラッグ描画のため）
    setMouseTracking(true);
    
    // レイアウト作成
    m_gridLayout = new QGridLayout(this);
    m_gridLayout->setSpacing(0);
    m_gridLayout->setContentsMargins(0, 0, 0, 0);
    
    // イベントフィルタを設定（自分自身のマウスイベントをキャッチ）
    installEventFilter(this);
    
    // 初期グリッド作成
    recreateGrid();
}

void DrawingCanvas::setGridSize(int newSize) {
    if (newSize == m_currentGridSize) return;
    
    m_currentGridSize = newSize;
    recreateGrid();
}

void DrawingCanvas::setCurrentColorIndex(int colorIndex) {
    m_currentColorIndex = colorIndex;
}

void DrawingCanvas::setCurrentPaletteRow(int paletteRow) {
    m_currentPaletteRow = paletteRow;
}

void DrawingCanvas::setPalettes(const std::vector<std::vector<QColor>>& palettes) {
    m_allPalettes = palettes;
}

void DrawingCanvas::setDrawingMode(DrawingTools::DrawingMode mode) {
    // スタンプ状態をリセット
    if (m_drawingMode == DrawingTools::Stamp) {
        m_isSelectingStamp = false;
        m_isDraggingStamp = false;
        m_stampPreviewRow = -1;
        m_stampPreviewCol = -1;
        updateAllGridCells();  // スタンプ関連の表示をクリア
    }
    
    m_drawingMode = mode;
    
    // 描画モード変更時のステータスメッセージ
    switch (mode) {
        case DrawingTools::Normal:
            emit statusMessageChanged("通常描画モード");
            break;
        case DrawingTools::Line:
            emit statusMessageChanged("直線描画モード - 開始点と終了点をクリック");
            break;
        case DrawingTools::Circle:
            emit statusMessageChanged("円描画モード - 正方形の対角2点をクリック");
            break;
        case DrawingTools::Rectangle:
            emit statusMessageChanged("矩形描画モード - 対角の2点をクリック");
            break;
        case DrawingTools::FloodFill:
            emit statusMessageChanged("塗りつぶしモード - 塗りつぶしたい領域をクリック");
            break;
        case DrawingTools::Stamp:
            emit statusMessageChanged("スタンプモード - 範囲選択してからドラッグ");
            break;
    }
    // 描画モード変更時はラインを中断
    m_isDrawingLine = false;
    
    // プレビュー履歴をクリア
    m_lastPreviewPixels.clear();
    
    // スタンププレビューもクリア
    m_stampPreviewRow = -1;
    m_stampPreviewCol = -1;
    
    // ハイライト表示をクリア
    updateAllGridCells();
    
    // paintEventでの描画もクリア
    update();
}

void DrawingCanvas::setColorIndices(const std::vector<std::vector<int>>& colorIndices) {
    // サイズチェック
    if (colorIndices.size() != m_currentGridSize || 
        (colorIndices.size() > 0 && colorIndices[0].size() != m_currentGridSize)) {
        return;
    }
    
    // データをコピー
    m_gridColorIndices = colorIndices;
    
    // UI更新
    update();
}

void DrawingCanvas::recreateGrid() {
    // 既存のグリッドセルをクリア
    for (auto& row : m_gridCells) {
        for (auto& cell : row) {
            if (cell) {
                m_gridLayout->removeWidget(cell);
                cell->deleteLater();
            }
        }
    }
    
    // データ構造をリサイズ
    m_gridCells.clear();
    m_gridCells.resize(m_currentGridSize);
    m_gridColorIndices.clear();
    m_gridColorIndices.resize(m_currentGridSize);
    
    // セルサイズを計算（16x16のときのサイズを基準とする）
    int cellSize = calculateCellSize();
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        m_gridCells[row].resize(m_currentGridSize);
        m_gridColorIndices[row].resize(m_currentGridSize, 0);
        
        for (int col = 0; col < m_currentGridSize; ++col) {
            QLabel *cell = new QLabel;
            cell->setFixedSize(cellSize, cellSize);
            
            // 32x32以上の場合は枠線なし、それ以外は全セルに枠線
            QString borderStyle;
            if (m_currentGridSize >= 32) {
                // 32x32以上は枠線なし（背景色のみ）
                borderStyle = "background-color: #222;";
            } else {
                // 32x32未満は全セルに枠線
                borderStyle = "background-color: #222; border: 1px solid #555;";
            }
            
            cell->setStyleSheet(borderStyle);
            // マウスイベントは親ウィジェット（DrawingCanvas）で処理するため、
            // 個別セルのEventFilterは不要
            
            m_gridCells[row][col] = cell;
            m_gridLayout->addWidget(cell, row, col);
        }
    }
}

void DrawingCanvas::updateGridCell(int row, int col) {
    if (row < 0 || row >= m_currentGridSize || col < 0 || col >= m_currentGridSize) return;
    if (row >= m_gridCells.size() || col >= m_gridCells[row].size() || !m_gridCells[row][col]) return;
    
    QColor cellColor;
    int colorIndex = m_gridColorIndices[row][col];
    
    if (colorIndex >= 0 && colorIndex < 16 && 
        m_currentPaletteRow < m_allPalettes.size() && 
        colorIndex < m_allPalettes[m_currentPaletteRow].size()) {
        cellColor = m_allPalettes[m_currentPaletteRow][colorIndex];
    } else {
        cellColor = QColor(34, 34, 34); // デフォルト背景色
    }
    
    // スタンプ選択中の矩形範囲をハイライト
    bool isInStampSelection = false;
    if (m_drawingMode == DrawingTools::Stamp && m_isSelectingStamp && 
        m_stampStartRow >= 0 && m_stampStartCol >= 0 && 
        m_stampEndRow >= 0 && m_stampEndCol >= 0) {
        int minRow = std::min(m_stampStartRow, m_stampEndRow);
        int maxRow = std::max(m_stampStartRow, m_stampEndRow);
        int minCol = std::min(m_stampStartCol, m_stampEndCol);
        int maxCol = std::max(m_stampStartCol, m_stampEndCol);
        
        // スタンプ選択のハイライトはpaintEventで処理するため、セル単位のハイライトは削除
    }
    
    QString styleSheet;
    bool hasPaintedColor = (colorIndex >= 0 && colorIndex < 16 && 
                           m_currentPaletteRow < m_allPalettes.size() && 
                           colorIndex < m_allPalettes[m_currentPaletteRow].size());
    
    if (row == m_cursorRow && col == m_cursorCol) {
        // カーソル位置は白い枠線
        styleSheet = QString("background-color: %1; border: 2px solid white;")
                    .arg(cellColor.name());
    } else if (hasPaintedColor) {
        // 色が塗られている場合は枠線なし
        styleSheet = QString("background-color: %1; border: none;")
                    .arg(cellColor.name());
    } else if (m_currentGridSize >= 32) {
        // 32x32以上で未塗装の場合は枠線なし
        styleSheet = QString("background-color: %1; border: none;")
                    .arg(cellColor.name());
    } else {
        // 32x32未満で未塗装の場合のみ枠線表示
        styleSheet = QString("background-color: %1; border: 1px solid #555;")
                    .arg(cellColor.name());
    }
    m_gridCells[row][col]->setStyleSheet(styleSheet);
    
    // updateGridCellは表示更新のみで、シグナルは発射しない（paintCellで発射する）
}

void DrawingCanvas::updateAllGridCells() {
    updateAllGridCells(false);  // デフォルトはプレビューのみの最適化を行う
}

void DrawingCanvas::updateAllGridCells(bool forceFullUpdate) {
    
    // 64x64以上の場合はプレビュー表示を簡素化（ただし強制全更新時やスタンプ選択時は除く）
    if (m_currentGridSize >= 64 && !forceFullUpdate && 
        !(m_drawingMode == DrawingTools::Stamp && m_isSelectingStamp)) {
        
        // 前回のプレビューピクセルを元に戻す
        for (const auto& pixel : m_lastPreviewPixels) {
            if (pixel.first >= 0 && pixel.first < m_currentGridSize && 
                pixel.second >= 0 && pixel.second < m_currentGridSize) {
                updateGridCell(pixel.first, pixel.second);
            }
        }
        m_lastPreviewPixels.clear();
        
        // プレビュー描画中のセルのみ更新
        if (m_drawingMode == DrawingTools::Line && m_isDrawingLine) {
            std::vector<std::pair<int, int>> linePixels = DrawingTools::getLinePixels(m_lineStartRow, m_lineStartCol, m_lineEndRow, m_lineEndCol);
            for (const auto& pixel : linePixels) {
                if (pixel.first >= 0 && pixel.first < m_currentGridSize && 
                    pixel.second >= 0 && pixel.second < m_currentGridSize) {
                    // プレビュー表示用に明るい緑色で白い枠線に設定
                    QString styleSheet = "background-color: #00ff00; border: 2px solid #ffffff;";
                    m_gridCells[pixel.first][pixel.second]->setStyleSheet(styleSheet);
                    m_lastPreviewPixels.push_back(pixel);
                }
            }
        } else if (m_drawingMode == DrawingTools::Circle && m_isDrawingLine) {
            int dx = m_lineEndCol - m_lineStartCol;
            int dy = m_lineEndRow - m_lineStartRow;
            int radius = static_cast<int>(sqrt(dx*dx + dy*dy) + 0.5);
            std::vector<std::pair<int, int>> circlePixels = DrawingTools::getCirclePixels(m_lineStartRow, m_lineStartCol, radius);
            for (const auto& pixel : circlePixels) {
                if (pixel.first >= 0 && pixel.first < m_currentGridSize && 
                    pixel.second >= 0 && pixel.second < m_currentGridSize) {
                    // プレビュー表示用に明るい緑色で白い枠線に設定
                    QString styleSheet = "background-color: #00ff00; border: 2px solid #ffffff;";
                    m_gridCells[pixel.first][pixel.second]->setStyleSheet(styleSheet);
                    m_lastPreviewPixels.push_back(pixel);
                }
            }
        } else if (m_drawingMode == DrawingTools::Rectangle && m_isDrawingLine) {
            std::vector<std::pair<int, int>> rectPixels = DrawingTools::getRectanglePixels(m_lineStartRow, m_lineStartCol, m_lineEndRow, m_lineEndCol);
            for (const auto& pixel : rectPixels) {
                if (pixel.first >= 0 && pixel.first < m_currentGridSize && 
                    pixel.second >= 0 && pixel.second < m_currentGridSize) {
                    // プレビュー表示用に明るい緑色で白い枠線に設定
                    QString styleSheet = "background-color: #00ff00; border: 2px solid #ffffff;";
                    m_gridCells[pixel.first][pixel.second]->setStyleSheet(styleSheet);
                    m_lastPreviewPixels.push_back(pixel);
                }
            }
        }
        return;  // 早期リターンで全セル更新を回避
    }
    
    // 64x64未満の場合は従来通り全セル更新
    // 直線・円プレビュー表示用のセット
    std::set<std::pair<int, int>> previewPixels;
    
    // 直線・円・矩形描画モード且つ描画中の場合、プレビューピクセルを取得
    if (m_drawingMode == DrawingTools::Line && m_isDrawingLine) {
        std::vector<std::pair<int, int>> linePixels = DrawingTools::getLinePixels(m_lineStartRow, m_lineStartCol, m_lineEndRow, m_lineEndCol);
        for (const auto& pixel : linePixels) {
            if (pixel.first >= 0 && pixel.first < m_currentGridSize && 
                pixel.second >= 0 && pixel.second < m_currentGridSize) {
                previewPixels.insert(pixel);
            }
        }
    } else if (m_drawingMode == DrawingTools::Circle && m_isDrawingLine) {
        // 正方形の対角2点から円を描画
        std::vector<std::pair<int, int>> circlePixels = DrawingTools::getCirclePixelsFromBounds(m_lineStartRow, m_lineStartCol, m_lineEndRow, m_lineEndCol);
        for (const auto& pixel : circlePixels) {
            if (pixel.first >= 0 && pixel.first < m_currentGridSize && 
                pixel.second >= 0 && pixel.second < m_currentGridSize) {
                previewPixels.insert(pixel);
            }
        }
    } else if (m_drawingMode == DrawingTools::Rectangle && m_isDrawingLine) {
        std::vector<std::pair<int, int>> rectPixels = DrawingTools::getRectanglePixels(m_lineStartRow, m_lineStartCol, m_lineEndRow, m_lineEndCol);
        for (const auto& pixel : rectPixels) {
            if (pixel.first >= 0 && pixel.first < m_currentGridSize && 
                pixel.second >= 0 && pixel.second < m_currentGridSize) {
                previewPixels.insert(pixel);
            }
        }
    }
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            if (row < m_gridCells.size() && col < m_gridCells[row].size() && m_gridCells[row][col]) {
                QColor cellColor;
                QString borderStyle;
                
                // 通常のセル色を取得
                int colorIndex = m_gridColorIndices[row][col];
                bool hasPaintedColor = (colorIndex >= 0 && colorIndex < 16 && 
                                       m_currentPaletteRow < m_allPalettes.size() && 
                                       colorIndex < m_allPalettes[m_currentPaletteRow].size());
                
                // スタンプ選択中の矩形範囲をハイライト
                bool isInStampSelection = false;
                if (m_drawingMode == DrawingTools::Stamp && m_isSelectingStamp && 
                    m_stampStartRow >= 0 && m_stampStartCol >= 0 && 
                    m_stampEndRow >= 0 && m_stampEndCol >= 0) {
                    int minRow = std::min(m_stampStartRow, m_stampEndRow);
                    int maxRow = std::max(m_stampStartRow, m_stampEndRow);
                    int minCol = std::min(m_stampStartCol, m_stampEndCol);
                    int maxCol = std::max(m_stampStartCol, m_stampEndCol);
                    
                    // デバッグ用: 最初の数回だけ出力
                    static int debugCount = 0;
                    if (debugCount < 3) {
                        qDebug() << "Stamp selection debug: mode=" << static_cast<int>(m_drawingMode) 
                                 << "isSelecting=" << m_isSelectingStamp
                                 << "bounds:" << minRow << maxRow << minCol << maxCol
                                 << "current:" << row << col;
                        debugCount++;
                    }
                    
                    // 矩形の外周のみをハイライト
                    if ((row == minRow || row == maxRow) && col >= minCol && col <= maxCol) {
                        isInStampSelection = true; // 上下の辺
                        if (debugCount < 5) qDebug() << "Stamp border (top/bottom):" << row << col;
                    } else if ((col == minCol || col == maxCol) && row >= minRow && row <= maxRow) {
                        isInStampSelection = true; // 左右の辺
                        if (debugCount < 5) qDebug() << "Stamp border (left/right):" << row << col;
                    }
                }
                
                // スタンププレビュー範囲をチェック
                bool isInStampPreview = false;
                if (m_drawingMode == DrawingTools::Stamp && m_isDraggingStamp && 
                    m_stampPreviewRow >= 0 && m_stampPreviewCol >= 0 && !m_stampData.empty()) {
                    int stampHeight = m_stampData.size();
                    int stampWidth = m_stampData[0].size();
                    
                    // デバッグ用: スタンププレビューの範囲を出力
                    static int previewDebugCount = 0;
                    if (previewDebugCount < 2) {
                        qDebug() << "Stamp preview debug: mode=" << static_cast<int>(m_drawingMode) 
                                 << "isDragging=" << m_isDraggingStamp
                                 << "previewPos:" << m_stampPreviewRow << m_stampPreviewCol
                                 << "stampSize:" << stampHeight << stampWidth
                                 << "current:" << row << col;
                        previewDebugCount++;
                    }
                    
                    if (row >= m_stampPreviewRow && row < m_stampPreviewRow + stampHeight &&
                        col >= m_stampPreviewCol && col < m_stampPreviewCol + stampWidth) {
                        isInStampPreview = true;
                        if (previewDebugCount < 5) qDebug() << "Stamp preview cell:" << row << col;
                    }
                }
                
                // 表示の優先順位: スタンプ選択 > スタンププレビュー > プレビューピクセル > 通常表示
                
                // スタンプ選択範囲の場合は赤い枠で表示
                if (isInStampSelection) {
                    if (hasPaintedColor) {
                        cellColor = m_allPalettes[m_currentPaletteRow][colorIndex];
                    } else {
                        cellColor = QColor(34, 34, 34); // デフォルトの背景色
                    }
                    borderStyle = "border: 2px solid red;";  // 赤い枠線でスタンプ選択範囲を表示
                }
                // スタンププレビューの場合は半透明で表示
                else if (isInStampPreview) {
                    int stampRow = row - m_stampPreviewRow;
                    int stampCol = col - m_stampPreviewCol;
                    int stampColorIndex = m_stampData[stampRow][stampCol];
                    
                    if (stampColorIndex >= 0 && stampColorIndex < 16 && 
                        m_currentPaletteRow < m_allPalettes.size() && 
                        stampColorIndex < m_allPalettes[m_currentPaletteRow].size()) {
                        cellColor = m_allPalettes[m_currentPaletteRow][stampColorIndex];
                        // StyleSheetでは半透明表現できないので、明度を下げて表現
                        cellColor = cellColor.darker(150);  
                    } else {
                        cellColor = QColor(100, 100, 100); // グレー
                    }
                    borderStyle = "border: 2px dashed blue;";  // 青い破線でプレビュー範囲を表示
                }
                // プレビューピクセルの場合は明るい緑で表示
                else if (previewPixels.count({row, col}) > 0) {
                    cellColor = QColor(0, 255, 0);  // 明るい緑色
                    borderStyle = "border: 2px solid #ffffff;";  // 白い枠線で目立たせる
                } else {
                    if (hasPaintedColor) {
                        cellColor = m_allPalettes[m_currentPaletteRow][colorIndex];
                    } else {
                        cellColor = QColor(34, 34, 34); // デフォルトの背景色
                    }
                    
                    // カーソル位置の場合は太い白い枠で表示
                    if (row == m_cursorRow && col == m_cursorCol) {
                        borderStyle = "border: 2px solid white;";
                    } else if (hasPaintedColor) {
                        // 色が塗られている場合は枠線なし
                        borderStyle = "border: none;";
                    } else if (m_currentGridSize >= 32) {
                        // 32x32以上で未塗装の場合は枠線なし
                        borderStyle = "border: none;";
                    } else {
                        // 32x32未満で未塗装の場合のみ枠線表示
                        borderStyle = "border: 1px solid #555;";
                    }
                }
                
                QString styleSheet = QString("background-color: %1; %2")
                                           .arg(cellColor.name())
                                           .arg(borderStyle);
                m_gridCells[row][col]->setStyleSheet(styleSheet);
            }
        }
    }
}

void DrawingCanvas::drawLineOnCanvas(int startRow, int startCol, int endRow, int endCol) {
    std::vector<std::pair<int, int>> linePixels = DrawingTools::getLinePixels(startRow, startCol, endRow, endCol);
    
    for (const auto& pixel : linePixels) {
        int row = pixel.first;
        int col = pixel.second;
        if (row >= 0 && row < m_currentGridSize && col >= 0 && col < m_currentGridSize) {
            if (row < m_gridColorIndices.size() && col < m_gridColorIndices[row].size()) {
                m_gridColorIndices[row][col] = m_currentColorIndex;
                updateGridCell(row, col);
                emit cellChanged(row, col, m_currentColorIndex);
            }
        }
    }
}

void DrawingCanvas::drawCircleOnCanvas(int startRow, int startCol, int endRow, int endCol) {
    // 正方形の対角2点から円を描画
    std::vector<std::pair<int, int>> circlePixels = DrawingTools::getCirclePixelsFromBounds(startRow, startCol, endRow, endCol);
    
    for (const auto& pixel : circlePixels) {
        int row = pixel.first;
        int col = pixel.second;
        if (row >= 0 && row < m_currentGridSize && col >= 0 && col < m_currentGridSize) {
            if (row < m_gridColorIndices.size() && col < m_gridColorIndices[row].size()) {
                m_gridColorIndices[row][col] = m_currentColorIndex;
                updateGridCell(row, col);
                emit cellChanged(row, col, m_currentColorIndex);
            }
        }
    }
}

bool DrawingCanvas::eventFilter(QObject *obj, QEvent *event) {
    // 新しいマウスイベントハンドラに統一するため、個別セルのイベント処理を削除
    // 基本的なイベント処理のみ残す
    return QWidget::eventFilter(obj, event);
}

void DrawingCanvas::paintCell(int row, int col, int colorIndex) {
    if (row >= 0 && row < m_currentGridSize && col >= 0 && col < m_currentGridSize) {
        m_gridColorIndices[row][col] = colorIndex;
        updateGridCell(row, col);
        emit cellChanged(row, col, colorIndex);
    }
}

void DrawingCanvas::syncFromLargeCanvas(const std::vector<std::vector<int>>& largeCanvasData, int startRow, int startCol) {
    // LargeCanvasの選択された領域からDrawingCanvasにデータをコピー
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            int largeRow = startRow + row;
            int largeCol = startCol + col;
            
            // 境界チェック
            if (largeRow >= 0 && largeRow < largeCanvasData.size() && 
                largeCol >= 0 && largeCol < largeCanvasData[largeRow].size()) {
                
                int colorIndex = largeCanvasData[largeRow][largeCol];
                m_gridColorIndices[row][col] = colorIndex;
            } else {
                // 範囲外の場合は未設定(-1)にする
                m_gridColorIndices[row][col] = -1;
            }
        }
    }
    
    // 全ての表示を更新（強制全更新）
    updateAllGridCells(true);
}

void DrawingCanvas::getCellFromPosition(const QPoint &pos, int &row, int &col) {
    row = -1;
    col = -1;
    
    // 各セルの位置を確認してヒットテスト
    for (int r = 0; r < m_currentGridSize; ++r) {
        for (int c = 0; c < m_currentGridSize; ++c) {
            if (r < m_gridCells.size() && c < m_gridCells[r].size() && m_gridCells[r][c]) {
                QRect cellRect = m_gridCells[r][c]->geometry();
                if (cellRect.contains(pos)) {
                    row = r;
                    col = c;
                    return;
                }
            }
        }
    }
}

void DrawingCanvas::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        int row, col;
        getCellFromPosition(event->pos(), row, col);
        
        if (row != -1 && col != -1) {
            if (m_drawingMode == DrawingTools::Normal) {
                // 通常描画モード
                m_isDragging = true;
                if (row < m_gridColorIndices.size() && col < m_gridColorIndices[row].size()) {
                    m_gridColorIndices[row][col] = m_currentColorIndex;
                    updateGridCell(row, col);
                    emit cellChanged(row, col, m_currentColorIndex);
                }
            } else if (m_drawingMode == DrawingTools::Line) {
                // 直線描画モード
                if (!m_isDrawingLine) {
                    // 直線の開始点を記録
                    m_isDrawingLine = true;
                    m_lineStartRow = row;
                    m_lineStartCol = col;
                    m_lineEndRow = row;
                    m_lineEndCol = col;
                } else {
                    // 直線の終了点を記録して直線を描画
                    m_lineEndRow = row;
                    m_lineEndCol = col;
                    drawLineOnCanvas(m_lineStartRow, m_lineStartCol, m_lineEndRow, m_lineEndCol);
                    m_isDrawingLine = false;
                    emit drawingCompleted();
                }
            } else if (m_drawingMode == DrawingTools::Circle) {
                // 円描画モード
                if (!m_isDrawingLine) {
                    // 円の中心点を記録
                    m_isDrawingLine = true;
                    m_lineStartRow = row;
                    m_lineStartCol = col;
                    m_lineEndRow = row;
                    m_lineEndCol = col;
                } else {
                    // 円の端点を記録して円を描画
                    m_lineEndRow = row;
                    m_lineEndCol = col;
                    drawCircleOnCanvas(m_lineStartRow, m_lineStartCol, m_lineEndRow, m_lineEndCol);
                    m_isDrawingLine = false;
                    emit drawingCompleted();
                }
            } else if (m_drawingMode == DrawingTools::Rectangle) {
                // 矩形描画モード
                if (!m_isDrawingLine) {
                    // 矩形の開始点を記録
                    m_isDrawingLine = true;
                    m_lineStartRow = row;
                    m_lineStartCol = col;
                    m_lineEndRow = row;
                    m_lineEndCol = col;
                } else {
                    // 矩形の終点を記録して矩形を描画
                    m_lineEndRow = row;
                    m_lineEndCol = col;
                    drawRectangleOnCanvas(m_lineStartRow, m_lineStartCol, m_lineEndRow, m_lineEndCol);
                    m_isDrawingLine = false;
                    emit drawingCompleted();
                }
            } else if (m_drawingMode == DrawingTools::FloodFill) {
                // 塗りつぶしモード（1クリックで実行）
                emit drawingStarted();  // 塗りつぶしのみ開始前の状態を保存
                floodFillOnCanvas(row, col, m_currentColorIndex);
                emit drawingCompleted();
            } else if (m_drawingMode == DrawingTools::Stamp) {
                // スタンプモード
                if (!m_isSelectingStamp && !m_isDraggingStamp) {
                    // 選択領域の開始
                    qDebug() << "Starting stamp selection at:" << row << "," << col;
                    m_isSelectingStamp = true;
                    m_stampStartRow = row;
                    m_stampStartCol = col;
                    m_stampEndRow = row;
                    m_stampEndCol = col;
                    emit statusMessageChanged("スタンプ範囲を選択中...");
                    qDebug() << "Calling updateAllGridCells() for stamp selection start";
                    updateAllGridCells();  // スタンプ選択範囲を表示
                } else if (m_isSelectingStamp) {
                    // 選択領域の確定とスタンプデータの作成
                    m_stampEndRow = row;
                    m_stampEndCol = col;
                    createStampData();
                    m_isSelectingStamp = false;
                    m_isDraggingStamp = true;
                    m_stampPreviewRow = -1;  // プレビュー位置をリセット
                    m_stampPreviewCol = -1;
                    emit statusMessageChanged("スタンプを配置する位置を選択...");
                    updateAllGridCells();  // 選択範囲を消してドラッグモードに移行
                } else if (m_isDraggingStamp) {
                    // スタンプの貼り付け
                    emit drawingStarted();
                    pasteStampAt(row, col);
                    emit drawingCompleted();
                    m_isDraggingStamp = false;
                    m_stampPreviewRow = -1;  // プレビュー位置をリセット
                    m_stampPreviewCol = -1;
                    emit statusMessageChanged("スタンプを配置しました");
                    updateAllGridCells();  // 最終的な表示更新
                }
            }
        }
    }
}

void DrawingCanvas::mouseMoveEvent(QMouseEvent *event) {
    if (m_isDragging && m_drawingMode == DrawingTools::Normal && (event->buttons() & Qt::LeftButton)) {
        int row, col;
        getCellFromPosition(event->pos(), row, col);
        
        if (row != -1 && col != -1 && row < m_gridColorIndices.size() && col < m_gridColorIndices[row].size()) {
            m_gridColorIndices[row][col] = m_currentColorIndex;
            updateGridCell(row, col);
            emit cellChanged(row, col, m_currentColorIndex);
        }
    } else if (m_drawingMode == DrawingTools::Line && m_isDrawingLine) {
        // 直線描画モードのプレビュー
        int row, col;
        getCellFromPosition(event->pos(), row, col);
        if (row != -1 && col != -1) {
            m_lineEndRow = row;
            m_lineEndCol = col;
            updateAllGridCells();
        }
    } else if (m_drawingMode == DrawingTools::Circle && m_isDrawingLine) {
        // 円描画モードのプレビュー
        int row, col;
        getCellFromPosition(event->pos(), row, col);
        if (row != -1 && col != -1) {
            m_lineEndRow = row;
            m_lineEndCol = col;
            updateAllGridCells();
        }
    } else if (m_drawingMode == DrawingTools::Rectangle && m_isDrawingLine) {
        // 矩形描画モードのプレビュー
        int row, col;
        getCellFromPosition(event->pos(), row, col);
        if (row != -1 && col != -1) {
            m_lineEndRow = row;
            m_lineEndCol = col;
            updateAllGridCells();
        }
    } else if (m_drawingMode == DrawingTools::Stamp && m_isSelectingStamp) {
        // スタンプ選択領域のプレビュー
        int row, col;
        getCellFromPosition(event->pos(), row, col);
        if (row != -1 && col != -1) {
            qDebug() << "Stamp selection dragging to:" << row << "," << col;
            m_stampEndRow = row;
            m_stampEndCol = col;
            qDebug() << "Calling updateAllGridCells() for stamp selection drag";
            updateAllGridCells();  // スタンプ選択範囲を再描画
        }
    } else if (m_drawingMode == DrawingTools::Stamp && m_isDraggingStamp) {
        // スタンプ貼り付けプレビュー
        int row, col;
        getCellFromPosition(event->pos(), row, col);
        if (row != -1 && col != -1) {
            m_stampPreviewRow = row;
            m_stampPreviewCol = col;
            updateAllGridCells();  // スタンププレビューを表示
        }
    }
}

void DrawingCanvas::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        if (m_isDragging && m_drawingMode == DrawingTools::Normal) {
            emit drawingCompleted();
        }
        m_isDragging = false;
    }
}

void DrawingCanvas::setCursorPosition(int row, int col) {
    if (row >= 0 && row < m_currentGridSize && col >= 0 && col < m_currentGridSize) {
        m_cursorRow = row;
        m_cursorCol = col;
        updateAllGridCells();  // カーソル表示を含めて更新
    }
}

int DrawingCanvas::calculateCellSize() const {
    // 16x16のときのサイズ（16px）を基準とし、全体サイズを固定
    const int baseSize = 16;  // 16x16のときの1セルサイズ
    const int baseGridSize = 16;  // 基準となるグリッドサイズ
    const int totalCanvasSize = baseSize * baseGridSize;  // 固定キャンバスサイズ（256px）
    
    // グリッドサイズに応じてセルサイズを計算
    int cellSize = totalCanvasSize / m_currentGridSize;
    
    // 最小サイズを2pxに制限（境界線を考慮）
    return std::max(2, cellSize);
}

void DrawingCanvas::drawRectangleOnCanvas(int startRow, int startCol, int endRow, int endCol) {
    std::vector<std::pair<int, int>> rectPixels = DrawingTools::getRectanglePixels(startRow, startCol, endRow, endCol);
    
    for (const auto& pixel : rectPixels) {
        int row = pixel.first;
        int col = pixel.second;
        
        if (row >= 0 && row < m_currentGridSize && col >= 0 && col < m_currentGridSize) {
            m_gridColorIndices[row][col] = m_currentColorIndex;
            updateGridCell(row, col);
            emit cellChanged(row, col, m_currentColorIndex);
        }
    }
}

void DrawingCanvas::floodFillOnCanvas(int startRow, int startCol, int newColorIndex) {
    if (startRow < 0 || startRow >= m_currentGridSize || 
        startCol < 0 || startCol >= m_currentGridSize) {
        return;
    }
    
    int targetColorIndex = m_gridColorIndices[startRow][startCol];
    
    // 同じ色の場合は何もしない
    if (targetColorIndex == newColorIndex) {
        return;
    }
    
    // スタックベースの塗りつぶしアルゴリズム
    std::vector<std::pair<int, int>> stack;
    stack.push_back({startRow, startCol});
    
    while (!stack.empty()) {
        std::pair<int, int> current = stack.back();
        stack.pop_back();
        
        int row = current.first;
        int col = current.second;
        
        // 境界チェック
        if (row < 0 || row >= m_currentGridSize || 
            col < 0 || col >= m_currentGridSize) {
            continue;
        }
        
        // 既に塗られている、または異なる色の場合はスキップ
        if (m_gridColorIndices[row][col] != targetColorIndex) {
            continue;
        }
        
        // 色を変更
        m_gridColorIndices[row][col] = newColorIndex;
        updateGridCell(row, col);
        emit cellChanged(row, col, newColorIndex);
        
        // 4方向の隣接セルをスタックに追加
        stack.push_back({row - 1, col});  // 上
        stack.push_back({row + 1, col});  // 下
        stack.push_back({row, col - 1});  // 左
        stack.push_back({row, col + 1});  // 右
    }
}

void DrawingCanvas::createStampData() {
    // 選択領域の正規化（開始点が終了点より大きい場合の調整）
    int minRow = std::min(m_stampStartRow, m_stampEndRow);
    int maxRow = std::max(m_stampStartRow, m_stampEndRow);
    int minCol = std::min(m_stampStartCol, m_stampEndCol);
    int maxCol = std::max(m_stampStartCol, m_stampEndCol);
    
    int height = maxRow - minRow + 1;
    int width = maxCol - minCol + 1;
    
    // スタンプデータを作成
    m_stampData.clear();
    m_stampData.resize(height);
    for (int i = 0; i < height; ++i) {
        m_stampData[i].resize(width);
        for (int j = 0; j < width; ++j) {
            int sourceRow = minRow + i;
            int sourceCol = minCol + j;
            if (sourceRow >= 0 && sourceRow < m_currentGridSize && 
                sourceCol >= 0 && sourceCol < m_currentGridSize) {
                m_stampData[i][j] = m_gridColorIndices[sourceRow][sourceCol];
            } else {
                m_stampData[i][j] = 0;  // 範囲外は0で埋める
            }
        }
    }
}

void DrawingCanvas::pasteStampAt(int targetRow, int targetCol) {
    if (m_stampData.empty()) return;
    
    int height = m_stampData.size();
    int width = m_stampData[0].size();
    
    // スタンプデータを貼り付け
    for (int i = 0; i < height; ++i) {
        for (int j = 0; j < width; ++j) {
            int destRow = targetRow + i;
            int destCol = targetCol + j;
            
            if (destRow >= 0 && destRow < m_currentGridSize && 
                destCol >= 0 && destCol < m_currentGridSize) {
                m_gridColorIndices[destRow][destCol] = m_stampData[i][j];
                updateGridCell(destRow, destCol);
                emit cellChanged(destRow, destCol, m_stampData[i][j]);
            }
        }
    }
}

void DrawingCanvas::handleSpaceKeyPress(int row, int col) {
    if (m_drawingMode == DrawingTools::Line || m_drawingMode == DrawingTools::Circle || m_drawingMode == DrawingTools::Rectangle) {
        if (!m_isDrawingLine) {
            // 開始点を設定
            m_lineStartRow = row;
            m_lineStartCol = col;
            m_lineEndRow = row;
            m_lineEndCol = col;
            m_isDrawingLine = true;
            
            if (m_drawingMode == DrawingTools::Line) {
                emit statusMessageChanged("直線の開始点を設定 - 終了点をスペースキーで指定");
            } else if (m_drawingMode == DrawingTools::Circle) {
                emit statusMessageChanged("円の1つ目の角を設定 - 対角をスペースキーで指定");
            } else if (m_drawingMode == DrawingTools::Rectangle) {
                emit statusMessageChanged("矩形の1つ目の角を設定 - 対角をスペースキーで指定");
            }
            
            updateAllGridCells(); // プレビューを表示
        } else {
            // 終了点を設定して描画実行
            m_lineEndRow = row;
            m_lineEndCol = col;
            
            emit drawingStarted();
            
            if (m_drawingMode == DrawingTools::Line) {
                drawLineOnCanvas(m_lineStartRow, m_lineStartCol, m_lineEndRow, m_lineEndCol);
                emit statusMessageChanged("直線を描画しました");
            } else if (m_drawingMode == DrawingTools::Circle) {
                drawCircleOnCanvas(m_lineStartRow, m_lineStartCol, m_lineEndRow, m_lineEndCol);
                emit statusMessageChanged("円を描画しました");
            } else if (m_drawingMode == DrawingTools::Rectangle) {
                drawRectangleOnCanvas(m_lineStartRow, m_lineStartCol, m_lineEndRow, m_lineEndCol);
                emit statusMessageChanged("矩形を描画しました");
            }
            
            emit drawingCompleted();
            
            // 状態をリセット
            m_isDrawingLine = false;
            m_lineStartRow = -1;
            m_lineStartCol = -1;
            m_lineEndRow = -1;
            m_lineEndCol = -1;
            
            // プレビューをクリア
            m_lastPreviewPixels.clear();
            updateAllGridCells();
        }
    }
}

void DrawingCanvas::updateLineEndPoint(int row, int col) {
    if (m_isDrawingLine) {
        m_lineEndRow = row;
        m_lineEndCol = col;
        updateAllGridCells(); // プレビューを更新
    }
}

