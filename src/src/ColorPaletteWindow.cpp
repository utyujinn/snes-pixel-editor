#include "ColorPaletteWindow.h"
#include "ColorEditDialog.h"
#include "DrawingCanvas.h"
#include "DrawingTools.h"
#include <QApplication>
#include <QSplitter>
#include <QGridLayout>
#include <QLabel>
#include <QWidget>
#include <QPushButton>
#include <QMenuBar>
#include <QAction>
#include <QFileDialog>
#include <QMouseEvent>
#include <QDebug>
#include <QEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QComboBox>
#include <QHBoxLayout>
#include <QScrollBar>
#include <QMessageBox>
#include <QFileInfo>
#include <vector>
#include <set>
#include <cmath>

ColorPaletteWindow::ColorPaletteWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Color Palette");
    resize(1024, 768);
    setMinimumSize(800, 600);
    
    // デフォルトパレットを生成
    m_allPalettes = ColorFileManager::generateDefaultPalettes();

    // メニューバーとアクションを作成
    QMenu *fileMenu = menuBar()->addMenu("&File");
    
    QAction *saveTileAction = new QAction("Save &Tile Data (.bin)...", this);
    fileMenu->addAction(saveTileAction);
    connect(saveTileAction, &QAction::triggered, this, &ColorPaletteWindow::saveTileData);
    
    QAction *loadTileAction = new QAction("Load &Tile Data (.bin)...", this);
    fileMenu->addAction(loadTileAction);
    connect(loadTileAction, &QAction::triggered, this, &ColorPaletteWindow::loadTileData);
    
    QAction *saveSNESPaletteAction = new QAction("Save &SNES Palette (.pal)...", this);
    fileMenu->addAction(saveSNESPaletteAction);
    connect(saveSNESPaletteAction, &QAction::triggered, this, &ColorPaletteWindow::saveSNESPalette);
    
    QAction *loadSNESPaletteAction = new QAction("Load S&NES Palette (.pal)...", this);
    fileMenu->addAction(loadSNESPaletteAction);
    connect(loadSNESPaletteAction, &QAction::triggered, this, &ColorPaletteWindow::loadSNESPalette);
    
    fileMenu->addSeparator();
    
    QAction *exitAction = new QAction("E&xit", this);
    fileMenu->addAction(exitAction);
    connect(exitAction, &QAction::triggered, &QApplication::quit);
    
    // Editメニューを追加
    QMenu *editMenu = menuBar()->addMenu("&Edit");
    
    QAction *undoAction = new QAction("&Undo", this);
    undoAction->setShortcut(QKeySequence::Undo);
    editMenu->addAction(undoAction);
    connect(undoAction, &QAction::triggered, this, &ColorPaletteWindow::undo);
    
    QAction *redoAction = new QAction("&Redo", this);
    redoAction->setShortcut(QKeySequence::Redo);
    editMenu->addAction(redoAction);
    connect(redoAction, &QAction::triggered, this, &ColorPaletteWindow::redo);
    
    editMenu->addSeparator();
    
    QAction *copyAction = new QAction("&Copy Grid", this);
    copyAction->setShortcut(QKeySequence::Copy);
    editMenu->addAction(copyAction);
    connect(copyAction, &QAction::triggered, this, &ColorPaletteWindow::copyGrid);
    
    QAction *pasteAction = new QAction("&Paste Grid", this);
    pasteAction->setShortcut(QKeySequence::Paste);
    editMenu->addAction(pasteAction);
    connect(pasteAction, &QAction::triggered, this, &ColorPaletteWindow::pasteGrid);
    
    editMenu->addSeparator();
    
    // 変換メニュー
    QMenu *transformMenu = editMenu->addMenu("&Transform");
    
    QAction *flipHAction = new QAction("Flip &Horizontal", this);
    transformMenu->addAction(flipHAction);
    connect(flipHAction, &QAction::triggered, this, &ColorPaletteWindow::flipHorizontal);
    
    QAction *flipVAction = new QAction("Flip &Vertical", this);
    transformMenu->addAction(flipVAction);
    connect(flipVAction, &QAction::triggered, this, &ColorPaletteWindow::flipVertical);
    
    transformMenu->addSeparator();
    
    QAction *rotateCWAction = new QAction("Rotate &Clockwise", this);
    transformMenu->addAction(rotateCWAction);
    connect(rotateCWAction, &QAction::triggered, this, &ColorPaletteWindow::rotateClockwise);
    
    QAction *rotateCCWAction = new QAction("Rotate C&ounter-Clockwise", this);
    transformMenu->addAction(rotateCCWAction);
    connect(rotateCCWAction, &QAction::triggered, this, &ColorPaletteWindow::rotateCounterClockwise);
    
    transformMenu->addSeparator();
    
    QAction *shiftUpAction = new QAction("Shift &Up", this);
    transformMenu->addAction(shiftUpAction);
    connect(shiftUpAction, &QAction::triggered, this, &ColorPaletteWindow::shiftUp);
    
    QAction *shiftDownAction = new QAction("Shift &Down", this);
    transformMenu->addAction(shiftDownAction);
    connect(shiftDownAction, &QAction::triggered, this, &ColorPaletteWindow::shiftDown);
    
    QAction *shiftLeftAction = new QAction("Shift &Left", this);
    transformMenu->addAction(shiftLeftAction);
    connect(shiftLeftAction, &QAction::triggered, this, &ColorPaletteWindow::shiftLeft);
    
    QAction *shiftRightAction = new QAction("Shift &Right", this);
    transformMenu->addAction(shiftRightAction);
    connect(shiftRightAction, &QAction::triggered, this, &ColorPaletteWindow::shiftRight);

    // 左側のウィジェット（大きなキャンバス）を作成
    QWidget *leftWidget = new QWidget;
    leftWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    
    QVBoxLayout *leftLayout = new QVBoxLayout(leftWidget);
    leftLayout->setContentsMargins(5, 5, 5, 5);
    
    // 大きなキャンバスビューアを作成
    m_largeCanvasViewer = new LargeCanvasViewer;
    m_largeCanvasViewer->setCanvasHeight(m_largeCanvasHeight);
    m_largeCanvasViewer->setPalettes(m_allPalettes);
    m_largeCanvasViewer->setGridSize(m_currentGridSize);
    
    // スクロールエリアの表示サイズを設定
    QScrollArea *scrollArea = m_largeCanvasViewer->getScrollArea();
    int totalWidth = LARGE_WIDTH * CELL_SIZE + (LARGE_WIDTH / 8 - 1) * GRID_LINE_THIN + (LARGE_WIDTH / 64) * GRID_LINE_THICK;
    int displayTotalHeight = DISPLAY_HEIGHT * 4 + (DISPLAY_HEIGHT / 8 - 1) * 1 + (DISPLAY_HEIGHT / 64) * 2;
    
    scrollArea->setMinimumWidth(totalWidth + 40);
    scrollArea->setMaximumWidth(totalWidth + 40);
    scrollArea->setFixedHeight(displayTotalHeight + 20);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setStyleSheet("background-color: #333;");
    
    leftLayout->addWidget(m_largeCanvasViewer, 0, Qt::AlignHCenter);
    
    // グリッドサイズ切り替えメニューを左側下部に追加
    QHBoxLayout *gridSizeLayout = new QHBoxLayout;
    
    QLabel *gridSizeLabel = new QLabel("Grid Size:");
    gridSizeLabel->setStyleSheet("color: white; font-weight: bold;");
    gridSizeLayout->addWidget(gridSizeLabel);
    
    QComboBox *gridSizeCombo = new QComboBox;
    gridSizeCombo->addItem("8x8", 8);
    gridSizeCombo->addItem("16x16", 16);
    gridSizeCombo->addItem("32x32", 32);
    gridSizeCombo->addItem("64x64", 64);
    gridSizeCombo->addItem("128x128", 128);
    gridSizeCombo->setCurrentIndex(1);  // 初期値は16x16
    
    connect(gridSizeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            [this, gridSizeCombo](int index) {
                int newSize = gridSizeCombo->itemData(index).toInt();
                if (!changeGridSize(newSize)) {
                    // キャンセルされた場合、元のサイズに戻す
                    for (int i = 0; i < gridSizeCombo->count(); ++i) {
                        if (gridSizeCombo->itemData(i).toInt() == m_currentGridSize) {
                            gridSizeCombo->setCurrentIndex(i);
                            break;
                        }
                    }
                }
            });
    
    gridSizeLayout->addWidget(gridSizeCombo);
    gridSizeLayout->addStretch();
    
    QWidget *gridSizeWidget = new QWidget;
    gridSizeWidget->setLayout(gridSizeLayout);
    leftLayout->addWidget(gridSizeWidget);
    
    // キャンバス高さ変更メニューを左側下部に追加
    QHBoxLayout *canvasHeightLayout = new QHBoxLayout;
    
    QLabel *canvasHeightLabel = new QLabel("Canvas Height:");
    canvasHeightLabel->setStyleSheet("color: white; font-weight: bold;");
    canvasHeightLayout->addWidget(canvasHeightLabel);
    
    m_canvasHeightCombo = new QComboBox;
    for (int height = 64; height <= 2048; height += 64) {
        QString label = QString("%1").arg(height);
        m_canvasHeightCombo->addItem(label, height);
    }
    m_canvasHeightCombo->setCurrentIndex(1);  // 初期値は128
    
    connect(m_canvasHeightCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            [this](int index) {
                int newHeight = m_canvasHeightCombo->itemData(index).toInt();
                if (!changeLargeCanvasHeight(newHeight)) {
                    // キャンセルされた場合、元の高さに戻す
                    for (int i = 0; i < m_canvasHeightCombo->count(); ++i) {
                        if (m_canvasHeightCombo->itemData(i).toInt() == m_largeCanvasHeight) {
                            m_canvasHeightCombo->setCurrentIndex(i);
                            break;
                        }
                    }
                }
            });
    
    canvasHeightLayout->addWidget(m_canvasHeightCombo);
    canvasHeightLayout->addStretch();
    
    QWidget *canvasHeightWidget = new QWidget;
    canvasHeightWidget->setLayout(canvasHeightLayout);
    leftLayout->addWidget(canvasHeightWidget);
    
    // 右側のウィジェットを作成
    QWidget *rightWidget = new QWidget;
    rightWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightWidget);
    
    // 右側の描画キャンバスを作成
    m_drawingCanvas = new DrawingCanvas;
    
    // DrawingCanvasとの接続を設定
    connect(m_drawingCanvas, &DrawingCanvas::cellChanged, this, 
            [this](int row, int col, int colorIndex) { 
                syncToLargeCanvas(row, col, colorIndex);
            });
    
    // 塗りつぶし開始時にUndo状態を保存（開始前の状態を保存）
    connect(m_drawingCanvas, &DrawingCanvas::drawingStarted, this, 
            [this]() {
                saveUndoState();
            });
    
    // 描画完了時にUndo状態を保存（描画後の状態のみ保存）
    connect(m_drawingCanvas, &DrawingCanvas::drawingCompleted, this, 
            [this]() {
                saveUndoState();
            });
    
    // ステータスメッセージの更新
    connect(m_drawingCanvas, &DrawingCanvas::statusMessageChanged, this, 
            &ColorPaletteWindow::setStatusMessage);
    
    // LargeCanvasViewerとの接続を設定
    connect(m_largeCanvasViewer, &LargeCanvasViewer::regionSelected, this,
            [this](int row, int col) {
                syncFromLargeCanvas(row, col);
            });
    
    // 初期設定を適用
    m_drawingCanvas->setPalettes(m_allPalettes);
    m_drawingCanvas->setCurrentColorIndex(m_currentColorIndex);
    m_drawingCanvas->setCurrentPaletteRow(m_currentPaletteRow);
    
    // LargeCanvasViewerにも初期パレット設定を適用
    m_largeCanvasViewer->setCurrentPaletteIndex(m_currentPaletteIndex);
    
    // 水平レイアウトでキャンバス+パレットボックスとペンツールを並べる
    QWidget *horizontalContainer = new QWidget;
    QHBoxLayout *horizontalLayout = new QHBoxLayout(horizontalContainer);
    horizontalLayout->setContentsMargins(0, 0, 0, 0);
    
    // キャンバス+パレットボックスを作成（1:1アスペクト比のキャンバスを保証）
    QWidget *canvasAndPaletteBox = new QWidget;
    canvasAndPaletteBox->setStyleSheet("border: 2px solid #666; background-color: #222;");
    QVBoxLayout *canvasAndPaletteLayout = new QVBoxLayout(canvasAndPaletteBox);
    canvasAndPaletteLayout->setContentsMargins(5, 5, 5, 5);
    
    // ミニキャンバスを1:1のアスペクト比で追加
    m_drawingCanvas->setFixedSize(256, 256);  // 正方形にする
    canvasAndPaletteLayout->addWidget(m_drawingCanvas, 0, Qt::AlignHCenter);
    
    // パレット管理を作成
    m_paletteManager = new PaletteManager;
    m_paletteManager->setPalettes(m_allPalettes);
    
    // PaletteManagerとの接続を設定
    connect(m_paletteManager, &PaletteManager::colorSelected, this, &ColorPaletteWindow::onPaletteColorSelected);
    connect(m_paletteManager, &PaletteManager::paletteChanged, this, &ColorPaletteWindow::onPaletteChanged);
    
    canvasAndPaletteLayout->addWidget(m_paletteManager, 0, Qt::AlignHCenter);
    
    horizontalLayout->addWidget(canvasAndPaletteBox);
    
    // 描画モード切り替えボタンを右側に縦配置
    QWidget *drawingModeWidget = new QWidget;
    QVBoxLayout *drawingModeLayout = new QVBoxLayout(drawingModeWidget);
    drawingModeLayout->setContentsMargins(5, 5, 5, 5);
    
    QPushButton *normalModeButton = new QPushButton("●");
    QPushButton *lineModeButton = new QPushButton("╱");
    QPushButton *circleModeButton = new QPushButton("○");
    QPushButton *rectangleModeButton = new QPushButton("□");
    QPushButton *floodFillModeButton = new QPushButton("▧");
    QPushButton *stampModeButton = new QPushButton("⊞");
    
    // ボタンのフォントサイズを大きく
    QString buttonStyle = "font-size: 24px; padding: 5px;";
    normalModeButton->setStyleSheet(buttonStyle);
    lineModeButton->setStyleSheet(buttonStyle);
    circleModeButton->setStyleSheet(buttonStyle);
    rectangleModeButton->setStyleSheet(buttonStyle);
    floodFillModeButton->setStyleSheet(buttonStyle);
    stampModeButton->setStyleSheet(buttonStyle);
    
    normalModeButton->setCheckable(true);
    lineModeButton->setCheckable(true);
    circleModeButton->setCheckable(true);
    rectangleModeButton->setCheckable(true);
    floodFillModeButton->setCheckable(true);
    stampModeButton->setCheckable(true);
    normalModeButton->setChecked(true);
    
    connect(normalModeButton, &QPushButton::clicked, this, &ColorPaletteWindow::setDrawingModeNormal);
    connect(lineModeButton, &QPushButton::clicked, this, &ColorPaletteWindow::setDrawingModeLine);
    connect(circleModeButton, &QPushButton::clicked, this, &ColorPaletteWindow::setDrawingModeCircle);
    connect(rectangleModeButton, &QPushButton::clicked, this, &ColorPaletteWindow::setDrawingModeRectangle);
    connect(floodFillModeButton, &QPushButton::clicked, this, &ColorPaletteWindow::setDrawingModeFloodFill);
    connect(stampModeButton, &QPushButton::clicked, this, &ColorPaletteWindow::setDrawingModeStamp);
    
    drawingModeLayout->addWidget(normalModeButton);
    drawingModeLayout->addWidget(lineModeButton);
    drawingModeLayout->addWidget(circleModeButton);
    drawingModeLayout->addWidget(rectangleModeButton);
    drawingModeLayout->addWidget(floodFillModeButton);
    drawingModeLayout->addWidget(stampModeButton);
    drawingModeLayout->addStretch();
    
    horizontalLayout->addWidget(drawingModeWidget);
    
    rightLayout->addWidget(horizontalContainer, 0, Qt::AlignHCenter);
    
    // Transform機能ボタン
    QWidget *transformWidget = new QWidget;
    QHBoxLayout *transformLayout = new QHBoxLayout(transformWidget);
    transformLayout->setContentsMargins(5, 5, 5, 5);
    
    QPushButton *flipHButton = new QPushButton("↔");
    QPushButton *flipVButton = new QPushButton("↕");
    QPushButton *rotateCWButton = new QPushButton("↻");
    QPushButton *rotateCCWButton = new QPushButton("↺");
    QPushButton *shiftUpButton = new QPushButton("↑");
    QPushButton *shiftDownButton = new QPushButton("↓");
    QPushButton *shiftLeftButton = new QPushButton("←");
    QPushButton *shiftRightButton = new QPushButton("→");
    
    // Transformボタンのフォントサイズを大きく（反転・回転は特に大きく）
    QString flipRotateButtonStyle = "font-size: 30px; padding: 3px;";  // 1.5倍に拡大
    QString shiftButtonStyle = "font-size: 20px; padding: 3px;";
    flipHButton->setStyleSheet(flipRotateButtonStyle);
    flipVButton->setStyleSheet(flipRotateButtonStyle);
    rotateCWButton->setStyleSheet(flipRotateButtonStyle);
    rotateCCWButton->setStyleSheet(flipRotateButtonStyle);
    shiftUpButton->setStyleSheet(shiftButtonStyle);
    shiftDownButton->setStyleSheet(shiftButtonStyle);
    shiftLeftButton->setStyleSheet(shiftButtonStyle);
    shiftRightButton->setStyleSheet(shiftButtonStyle);
    
    flipHButton->setToolTip("水平反転");
    flipVButton->setToolTip("垂直反転");
    rotateCWButton->setToolTip("時計回り回転");
    rotateCCWButton->setToolTip("反時計回り回転");
    shiftUpButton->setToolTip("上シフト");
    shiftDownButton->setToolTip("下シフト");
    shiftLeftButton->setToolTip("左シフト");
    shiftRightButton->setToolTip("右シフト");
    
    connect(flipHButton, &QPushButton::clicked, this, &ColorPaletteWindow::flipHorizontal);
    connect(flipVButton, &QPushButton::clicked, this, &ColorPaletteWindow::flipVertical);
    connect(rotateCWButton, &QPushButton::clicked, this, &ColorPaletteWindow::rotateClockwise);
    connect(rotateCCWButton, &QPushButton::clicked, this, &ColorPaletteWindow::rotateCounterClockwise);
    connect(shiftUpButton, &QPushButton::clicked, this, &ColorPaletteWindow::shiftUp);
    connect(shiftDownButton, &QPushButton::clicked, this, &ColorPaletteWindow::shiftDown);
    connect(shiftLeftButton, &QPushButton::clicked, this, &ColorPaletteWindow::shiftLeft);
    connect(shiftRightButton, &QPushButton::clicked, this, &ColorPaletteWindow::shiftRight);
    
    transformLayout->addWidget(flipHButton);
    transformLayout->addWidget(flipVButton);
    transformLayout->addWidget(rotateCWButton);
    transformLayout->addWidget(rotateCCWButton);
    transformLayout->addWidget(shiftUpButton);
    transformLayout->addWidget(shiftDownButton);
    transformLayout->addWidget(shiftLeftButton);
    transformLayout->addWidget(shiftRightButton);
    
    rightLayout->addStretch();

    // メインレイアウト構成（上部にTransform、下部に左右分割）
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    
    // 上部にTransform機能を配置
    transformWidget->setParent(centralWidget);
    mainLayout->addWidget(transformWidget, 0, Qt::AlignHCenter);
    
    // 下部に左右スプリッター
    QSplitter *splitter = new QSplitter(Qt::Horizontal, centralWidget);
    splitter->addWidget(leftWidget);
    splitter->addWidget(rightWidget);
    splitter->setChildrenCollapsible(false);
    mainLayout->addWidget(splitter);
    
    // 下部にステータス表示
    m_statusLabel = new QLabel("カーソル座標: 00");
    m_statusLabel->setStyleSheet("color: white; background-color: #333; padding: 5px; font-family: monospace;");
    mainLayout->addWidget(m_statusLabel);
    
    // ステータスメッセージ自動クリア用タイマー
    m_statusTimer = new QTimer(this);
    m_statusTimer->setSingleShot(true);
    connect(m_statusTimer, &QTimer::timeout, this, [this]() {
        m_currentStatusMessage.clear();
        updateStatusDisplay();
    });
    
    setCentralWidget(centralWidget);
    
    // 初期カーソル位置を表示
    updateCursorDisplay();
    
    // 初期の大きなキャンバス表示を更新
    updateLargeCanvasView();
    
    // パレットの一番上を選択状態で起動
    m_paletteManager->setCurrentPaletteRow(0);
    m_paletteManager->setCurrentColorIndex(0);
    
    // デフォルト色をパレット0のインデックス0に設定
    m_currentColorIndex = 0;
    m_currentPaletteRow = 0;
    m_currentColor = m_allPalettes[0][0];
    m_drawingCanvas->setCurrentColorIndex(0);
    
    // 初期同期: LargeCanvasの選択領域をDrawingCanvasに同期
    syncFromLargeCanvas(m_selectedLargeRow, m_selectedLargeCol);
    
    // 初期カーソル位置を設定
    updateCursorDisplay();
    
    // フォーカスポリシーを設定（キーボードイベントを受け取るため）
    setFocusPolicy(Qt::StrongFocus);
    
    // 入力管理を初期化（マウス処理はCanvasWidgetに委譲）
    m_inputManager = new InputManager(this);
    m_inputManager->setActiveWindow(this);
    
    // InputManagerとの接続を設定（キーボードイベントのみ）
    connect(m_inputManager, &InputManager::largeCanvasMove, this, 
            [this](int dRow, int dCol) { moveLargeCanvasSelection(dRow, dCol); });
    connect(m_inputManager, &InputManager::smallCanvasMove, this,
            [this](int dRow, int dCol) { moveCursor(dRow, dCol); });
    connect(m_inputManager, &InputManager::paletteMove, this,
            [this](int dRow, int dCol) { 
                m_paletteManager->navigatePalette(dRow, dCol);
                updateStatusDisplay();  // パレット移動時にステータスを更新
            });
    connect(m_inputManager, &InputManager::spacePressed, this,
            [this]() { paintCurrentCell(); });
    connect(m_inputManager, &InputManager::cutRequested, this,
            [this]() { cutGrid(); });
    connect(m_inputManager, &InputManager::copyRequested, this,
            [this]() { copyGrid(); });
    connect(m_inputManager, &InputManager::pasteRequested, this,
            [this]() { pasteGrid(); });
    
    // アプリケーション全体のキーイベントを監視
    qApp->installEventFilter(m_inputManager);
    
    // マウス追跡を有効化
    setMouseTracking(true);
    
    // 初期状態をUndoスタックに保存
    saveUndoState();
}

void ColorPaletteWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
}

// カラーボタンがクリックされたときの処理
void ColorPaletteWindow::onPaletteColorSelected(int paletteRow, int colorIndex) {
    // パレットを切り替える
    if (paletteRow != m_currentPaletteIndex) {
        m_currentPaletteIndex = paletteRow;
        
        // すべてのコンポーネントにパレット変更を同期
        m_largeCanvasViewer->setCurrentPaletteIndex(paletteRow);
        m_drawingCanvas->setCurrentPaletteRow(paletteRow);
        m_drawingCanvas->updateAllGridCells();  // キャンバスの色を更新
        m_largeCanvasViewer->updateDisplay();   // 大きなキャンバスの色を更新
    }
    
    // 現在の色を設定（パレット内の色インデックス）
    m_currentColorIndex = colorIndex;
    m_currentColor = m_allPalettes[paletteRow][colorIndex];
    m_currentPaletteRow = paletteRow;
    
    // DrawingCanvasにも色インデックスを同期
    m_drawingCanvas->setCurrentColorIndex(colorIndex);
    
    // パレット選択時にもステータスを更新
    updateStatusDisplay();
}

void ColorPaletteWindow::onPaletteChanged(const std::vector<std::vector<QColor>>& palettes) {
    // 更新されたパレットを保存
    m_allPalettes = palettes;
    
    // 全てのコンポーネントにパレット変更を同期
    m_largeCanvasViewer->setPalettes(palettes);
    m_drawingCanvas->setPalettes(palettes);
    
    // もし現在選択中の色が変更された場合、現在の色も更新
    if (m_currentPaletteRow < palettes.size() && m_currentColorIndex < palettes[m_currentPaletteRow].size()) {
        m_currentColor = palettes[m_currentPaletteRow][m_currentColorIndex];
    }
    
    // 現在のパレットの色が変更された場合、グリッドを更新
    m_drawingCanvas->updateAllGridCells();
    m_largeCanvasViewer->updateDisplay();
}

// イベントフィルター（InputManagerに移動済みのため、基本動作のみ）
bool ColorPaletteWindow::eventFilter(QObject *obj, QEvent *event) {
    // InputManagerに委譲されているため、ここでは基本動作のみ
    return QMainWindow::eventFilter(obj, event);
}

// 現在選択されているパレットインデックスを取得
int ColorPaletteWindow::getCurrentPaletteIndex() const {
    return m_currentColorIndex;
}

// スロットとイベントハンドラの実装

// カーソル移動 - 後で実装される

// 現在のセルを塗る
void ColorPaletteWindow::paintCurrentCell() {
    // DrawingCanvasで処理
    m_drawingCanvas->paintCell(m_cursorRow, m_cursorCol, m_currentColorIndex);
    updateCursorDisplay();  // カーソル表示も含めて更新
}

// 大きなキャンバスの選択枠移動
void ColorPaletteWindow::moveLargeCanvasSelection(int dRow, int dCol) {
    // 8マス単位で移動
    int newRow = m_selectedLargeRow + (dRow * 8);
    int newCol = m_selectedLargeCol + (dCol * 8);
    
    // 境界チェック（Grid Sizeを考慮）
    if (newRow >= 0 && newRow + m_currentGridSize <= m_largeCanvasHeight &&
        newCol >= 0 && newCol + m_currentGridSize <= LARGE_WIDTH) {
        m_selectedLargeRow = newRow;
        m_selectedLargeCol = newCol;
        
        // LargeCanvasViewerに新しい選択領域を通知
        m_largeCanvasViewer->selectRegion(m_selectedLargeRow, m_selectedLargeCol);
        
        // 自動スクロールで選択領域を表示範囲内に保つ
        m_largeCanvasViewer->ensureRegionVisible(m_selectedLargeRow, m_selectedLargeCol, m_currentGridSize);
        
        // 表示を更新
        updateLargeCanvasView();
        updateLargeCanvasDisplay();
        updateStatusDisplay();
    }
}

// カーソル位置の表示を更新
void ColorPaletteWindow::updateCursorDisplay() {
    // DrawingCanvasにカーソル位置を設定
    m_drawingCanvas->setCursorPosition(m_cursorRow, m_cursorCol);
    // ステータス表示を更新
    updateStatusDisplay();
}

// ファイル保存機能

void ColorPaletteWindow::saveTileData() {
    QString filePath = QFileDialog::getSaveFileName(this, "Save Tile Data", "", "Binary Files (*.bin);;All Files (*)");
    if (filePath.isEmpty()) return;
    
    // 大きなキャンバスのデータを取得
    const std::vector<std::vector<int>>& canvasData = m_largeCanvasViewer->getColorIndices();
    
    if (ColorFileManager::saveTileData(filePath, canvasData)) {
        QMessageBox::information(this, "Save Successful", "Tile data saved successfully in 4BPP SNES/PC Engine format.");
    } else {
        QMessageBox::critical(this, "Save Failed", "Failed to save tile data.");
    }
}

void ColorPaletteWindow::loadTileData() {
    QString filePath = QFileDialog::getOpenFileName(this, "Load Tile Data", "", "Binary Files (*.bin);;All Files (*)");
    if (filePath.isEmpty()) return;
    
    // 固定幅（128）でファイルサイズから高さを自動計算
    int width = LARGE_WIDTH;
    int calculatedHeight = 0;
    
    std::vector<std::vector<int>> loadedData;
    if (ColorFileManager::loadTileDataAutoHeight(filePath, loadedData, width, calculatedHeight)) {
        // 計算された高さが現在と異なる場合、キャンバス高さを変更
        if (calculatedHeight != m_largeCanvasHeight) {
            m_largeCanvasHeight = calculatedHeight;
            
            // UIのコンボボックスも更新
            if (m_canvasHeightCombo) {
                // コンボボックス内から対応するインデックスを検索
                for (int i = 0; i < m_canvasHeightCombo->count(); ++i) {
                    if (m_canvasHeightCombo->itemData(i).toInt() == calculatedHeight) {
                        m_canvasHeightCombo->setCurrentIndex(i);
                        break;
                    }
                }
            }
            
            // LargeCanvasViewerのキャンバス高さを更新
            m_largeCanvasViewer->setCanvasHeight(calculatedHeight);
        }
        
        // LargeCanvasViewerにデータを設定
        m_largeCanvasViewer->setColorIndices(loadedData);
        
        // 表示を更新
        updateLargeCanvasDisplay();
        
        QMessageBox::information(this, "Load Successful", 
            QString("Tile data loaded successfully from 4BPP SNES/PC Engine format.\nCanvas size: %1x%2\nCanvas height adjusted to match file size.")
                .arg(width).arg(calculatedHeight));
    } else {
        QMessageBox::critical(this, "Load Failed", 
            "Failed to load tile data.\nPossible causes:\n- Invalid file format\n- File size doesn't match expected tile structure\nCheck the console output for detailed error information.");
    }
}

void ColorPaletteWindow::saveSNESPalette() {
    QString filePath = QFileDialog::getSaveFileName(this, "Save SNES Palette", "", "Palette Files (*.pal);;Binary Files (*.bin);;All Files (*)");
    if (filePath.isEmpty()) return;
    
    if (ColorFileManager::saveSNESPalette(filePath, m_allPalettes)) {
        QMessageBox::information(this, "Save Successful", 
            QString("SNES palette saved successfully in 15bit BGR format.\n"
                    "File: %1\n"
                    "Format: 16 palettes × 16 colors × 2 bytes = %2 bytes total")
                .arg(QFileInfo(filePath).fileName())
                .arg(16 * 16 * 2));
    } else {
        QMessageBox::critical(this, "Save Failed", "Failed to save SNES palette.");
    }
}

void ColorPaletteWindow::loadSNESPalette() {
    QString filePath = QFileDialog::getOpenFileName(this, "Load SNES Palette", "", "Palette Files (*.pal);;Binary Files (*.bin);;All Files (*)");
    if (filePath.isEmpty()) return;
    
    std::vector<std::vector<QColor>> loadedPalettes;
    if (ColorFileManager::loadSNESPalette(filePath, loadedPalettes)) {
        m_allPalettes = loadedPalettes;
        
        // 全てのコンポーネントにパレットを更新
        m_drawingCanvas->setPalettes(m_allPalettes);
        m_largeCanvasViewer->setPalettes(m_allPalettes);
        m_paletteManager->setPalettes(m_allPalettes);
        
        // 表示を更新
        m_drawingCanvas->updateAllGridCells();
        m_largeCanvasViewer->updateDisplay();
        
        QMessageBox::information(this, "Load Successful", 
            QString("SNES palette loaded successfully from 15bit BGR format.\n"
                    "File: %1\n"
                    "Format: 16 palettes × 16 colors = %2 colors total")
                .arg(QFileInfo(filePath).fileName())
                .arg(16 * 16));
    } else {
        QMessageBox::critical(this, "Load Failed", "Failed to load SNES palette.");
    }
}

// マウスイベントハンドラはDrawingCanvasにInputManagerで処理されるため不要
void ColorPaletteWindow::mouseReleaseEvent(QMouseEvent *event) {
    QMainWindow::mouseReleaseEvent(event);
}

void ColorPaletteWindow::mousePressEvent(QMouseEvent *event) {
    QMainWindow::mousePressEvent(event);
}

void ColorPaletteWindow::mouseMoveEvent(QMouseEvent *event) {
    QMainWindow::mouseMoveEvent(event);
}

void ColorPaletteWindow::wheelEvent(QWheelEvent *event) {
    // LargeCanvasViewerで処理
    QScrollArea *scrollArea = m_largeCanvasViewer->getScrollArea();
    if (scrollArea && scrollArea->geometry().contains(mapFromGlobal(event->globalPosition().toPoint()))) {
        int delta = event->angleDelta().y();
        if (delta != 0) {
            // 8マス分のピクセル数を計算（セルサイズ + グリッドライン考慮）
            int scrollStep = 8 * CELL_SIZE + (8 / 8 - 1) * GRID_LINE_THIN; // 8マス = 8*4 + 0*1 = 32px
            
            QScrollBar *vScrollBar = scrollArea->verticalScrollBar();
            int currentValue = vScrollBar->value();
            int newValue;
            
            if (delta > 0) { // 上スクロール
                newValue = currentValue - scrollStep;
            } else { // 下スクロール  
                newValue = currentValue + scrollStep;
            }
            
            // 境界チェックして8マス単位に調整
            newValue = std::max(0, std::min(newValue, vScrollBar->maximum()));
            newValue = (newValue / scrollStep) * scrollStep; // 8マス単位に丸める
            
            vScrollBar->setValue(newValue);
            event->accept();
            return;
        }
    }
    
    QMainWindow::wheelEvent(event);
}

// 描画モード切り替えスロット
void ColorPaletteWindow::setDrawingModeNormal() {
    m_drawingCanvas->setDrawingMode(DrawingTools::Normal);
    // ボタンの状態を更新
    QPushButton *normalButton = qobject_cast<QPushButton*>(sender());
    if (normalButton) {
        normalButton->setChecked(true);
        // 他のボタンのチェックを外す
        QWidget *parent = normalButton->parentWidget();
        if (parent) {
            QList<QPushButton*> buttons = parent->findChildren<QPushButton*>();
            for (QPushButton *btn : buttons) {
                if (btn != normalButton) {
                    btn->setChecked(false);
                }
            }
        }
    }
}

void ColorPaletteWindow::setDrawingModeLine() {
    m_drawingCanvas->setDrawingMode(DrawingTools::Line);
    // ボタンの状態を更新
    QPushButton *lineButton = qobject_cast<QPushButton*>(sender());
    if (lineButton) {
        lineButton->setChecked(true);
        // 他のボタンのチェックを外す
        QWidget *parent = lineButton->parentWidget();
        if (parent) {
            QList<QPushButton*> buttons = parent->findChildren<QPushButton*>();
            for (QPushButton *btn : buttons) {
                if (btn != lineButton) {
                    btn->setChecked(false);
                }
            }
        }
    }
}

void ColorPaletteWindow::setDrawingModeCircle() {
    m_drawingCanvas->setDrawingMode(DrawingTools::Circle);
    // ボタンの状態を更新
    QPushButton *circleButton = qobject_cast<QPushButton*>(sender());
    if (circleButton) {
        circleButton->setChecked(true);
        // 他のボタンのチェックを外す
        QWidget *parent = circleButton->parentWidget();
        if (parent) {
            QList<QPushButton*> buttons = parent->findChildren<QPushButton*>();
            for (QPushButton *btn : buttons) {
                if (btn != circleButton) {
                    btn->setChecked(false);
                }
            }
        }
    }
}

void ColorPaletteWindow::setDrawingModeRectangle() {
    m_drawingCanvas->setDrawingMode(DrawingTools::Rectangle);
    // ボタンの状態を更新
    QPushButton *rectangleButton = qobject_cast<QPushButton*>(sender());
    if (rectangleButton) {
        rectangleButton->setChecked(true);
        // 他のボタンのチェックを外す
        QWidget *parent = rectangleButton->parentWidget();
        if (parent) {
            QList<QPushButton*> buttons = parent->findChildren<QPushButton*>();
            for (QPushButton *btn : buttons) {
                if (btn != rectangleButton) {
                    btn->setChecked(false);
                }
            }
        }
    }
}

void ColorPaletteWindow::setDrawingModeFloodFill() {
    m_drawingCanvas->setDrawingMode(DrawingTools::FloodFill);
    // ボタンの状態を更新
    QPushButton *floodFillButton = qobject_cast<QPushButton*>(sender());
    if (floodFillButton) {
        floodFillButton->setChecked(true);
        // 他のボタンのチェックを外す
        QWidget *parent = floodFillButton->parentWidget();
        if (parent) {
            QList<QPushButton*> buttons = parent->findChildren<QPushButton*>();
            for (QPushButton *btn : buttons) {
                if (btn != floodFillButton) {
                    btn->setChecked(false);
                }
            }
        }
    }
}

void ColorPaletteWindow::setDrawingModeStamp() {
    m_drawingCanvas->setDrawingMode(DrawingTools::Stamp);
    // ボタンの状態を更新
    QPushButton *stampButton = qobject_cast<QPushButton*>(sender());
    if (stampButton) {
        stampButton->setChecked(true);
        // 他のボタンのチェックを外す
        QWidget *parent = stampButton->parentWidget();
        if (parent) {
            QList<QPushButton*> buttons = parent->findChildren<QPushButton*>();
            for (QPushButton *btn : buttons) {
                if (btn != stampButton) {
                    btn->setChecked(false);
                }
            }
        }
    }
}

void ColorPaletteWindow::copyGrid() {
    // 現在の右側の描画キャンバスのデータをコピー
    m_clipboardData = m_drawingCanvas->getColorIndices();
    m_hasClipboardData = true;
}

void ColorPaletteWindow::cutGrid() {
    // カット操作前にUndo状態を保存
    saveUndoState();
    
    // 現在の右側の描画キャンバスのデータをコピー
    m_clipboardData = m_drawingCanvas->getColorIndices();
    m_hasClipboardData = true;
    
    // グリッドを0（パレットインデックス0）で埋める
    std::vector<std::vector<int>> clearData(m_currentGridSize, std::vector<int>(m_currentGridSize, 0));
    m_drawingCanvas->setColorIndices(clearData);
    
    // 大きなキャンバスにも全セルを同期
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            syncToLargeCanvas(row, col, 0);
        }
    }
    updateLargeCanvasDisplay();
}

void ColorPaletteWindow::pasteGrid() {
    if (!m_hasClipboardData) {
        return;
    }
    
    // ペースト操作前にUndo状態を保存
    saveUndoState();
    
    // DrawingCanvasに貼り付け（サイズ調整付き）
    int clipboardSize = m_clipboardData.size();
    std::vector<std::vector<int>> targetData(m_currentGridSize, std::vector<int>(m_currentGridSize, 0));
    
    for (int row = 0; row < m_currentGridSize && row < clipboardSize; ++row) {
        for (int col = 0; col < m_currentGridSize && col < m_clipboardData[row].size(); ++col) {
            targetData[row][col] = m_clipboardData[row][col];
        }
    }
    
    // DrawingCanvasのデータを更新
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            m_drawingCanvas->paintCell(row, col, targetData[row][col]);
        }
    }
}

void ColorPaletteWindow::saveUndoState() {
    // 現在の描画キャンバスの状態を保存
    pushUndoState(m_drawingCanvas->getColorIndices());
}

void ColorPaletteWindow::pushUndoState(const std::vector<std::vector<int>>& canvasState) {
    // Undoスタックに状態を追加
    m_undoStack.push_back(canvasState);
    
    // 最大サイズを超えた場合、古い状態を削除
    if (m_undoStack.size() > MAX_UNDO_STEPS) {
        m_undoStack.erase(m_undoStack.begin());
    }
    
    // 新しい操作が実行されたため、Redoスタックをクリア
    m_redoStack.clear();
}

void ColorPaletteWindow::undo() {
    if (m_undoStack.size() <= 1) {
        return; // 最初の状態は残しておく
    }
    
    // 現在の状態をRedoスタックに保存
    m_redoStack.push_back(m_drawingCanvas->getColorIndices());
    
    // Undoスタックから最新の状態を削除
    m_undoStack.pop_back();
    
    // 一つ前の状態を復元
    const auto& previousState = m_undoStack.back();
    
    // DrawingCanvasの状態を復元
    for (int row = 0; row < m_currentGridSize && row < previousState.size(); ++row) {
        for (int col = 0; col < m_currentGridSize && col < previousState[row].size(); ++col) {
            m_drawingCanvas->paintCell(row, col, previousState[row][col]);
        }
    }
}

void ColorPaletteWindow::redo() {
    if (m_redoStack.empty()) {
        return;
    }
    
    // 現在の状態をUndoスタックに保存
    m_undoStack.push_back(m_drawingCanvas->getColorIndices());
    
    // Redoスタックから状態を取得
    const auto& nextState = m_redoStack.back();
    m_redoStack.pop_back();
    
    // DrawingCanvasの状態を復元
    for (int row = 0; row < m_currentGridSize && row < nextState.size(); ++row) {
        for (int col = 0; col < m_currentGridSize && col < nextState[row].size(); ++col) {
            m_drawingCanvas->paintCell(row, col, nextState[row][col]);
        }
    }
}

void ColorPaletteWindow::flipHorizontal() {
    saveUndoState();
    
    auto currentData = m_drawingCanvas->getColorIndices();
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize / 2; ++col) {
            int oppositeCol = m_currentGridSize - 1 - col;
            int temp = currentData[row][col];
            currentData[row][col] = currentData[row][oppositeCol];
            currentData[row][oppositeCol] = temp;
        }
    }
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            m_drawingCanvas->paintCell(row, col, currentData[row][col]);
        }
    }
    saveUndoState();
}

void ColorPaletteWindow::flipVertical() {
    saveUndoState();
    
    auto currentData = m_drawingCanvas->getColorIndices();
    for (int row = 0; row < m_currentGridSize / 2; ++row) {
        int oppositeRow = m_currentGridSize - 1 - row;
        for (int col = 0; col < m_currentGridSize; ++col) {
            int temp = currentData[row][col];
            currentData[row][col] = currentData[oppositeRow][col];
            currentData[oppositeRow][col] = temp;
        }
    }
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            m_drawingCanvas->paintCell(row, col, currentData[row][col]);
        }
    }
    saveUndoState();
}

void ColorPaletteWindow::rotateClockwise() {
    saveUndoState();
    
    auto currentData = m_drawingCanvas->getColorIndices();
    std::vector<std::vector<int>> rotatedData(m_currentGridSize, std::vector<int>(m_currentGridSize, 0));
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            rotatedData[col][m_currentGridSize - 1 - row] = currentData[row][col];
        }
    }
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            m_drawingCanvas->paintCell(row, col, rotatedData[row][col]);
        }
    }
    saveUndoState();
}

void ColorPaletteWindow::rotateCounterClockwise() {
    saveUndoState();
    
    auto currentData = m_drawingCanvas->getColorIndices();
    std::vector<std::vector<int>> rotatedData(m_currentGridSize, std::vector<int>(m_currentGridSize, 0));
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            rotatedData[m_currentGridSize - 1 - col][row] = currentData[row][col];
        }
    }
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            m_drawingCanvas->paintCell(row, col, rotatedData[row][col]);
        }
    }
    saveUndoState();
}

void ColorPaletteWindow::shiftUp() {
    saveUndoState();
    
    auto currentData = m_drawingCanvas->getColorIndices();
    std::vector<std::vector<int>> shiftedData(m_currentGridSize, std::vector<int>(m_currentGridSize, 0));
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            int newRow = (row - 1 + m_currentGridSize) % m_currentGridSize;
            shiftedData[newRow][col] = currentData[row][col];
        }
    }
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            m_drawingCanvas->paintCell(row, col, shiftedData[row][col]);
        }
    }
    saveUndoState();
}

void ColorPaletteWindow::shiftDown() {
    saveUndoState();
    
    auto currentData = m_drawingCanvas->getColorIndices();
    std::vector<std::vector<int>> shiftedData(m_currentGridSize, std::vector<int>(m_currentGridSize, 0));
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            int newRow = (row + 1) % m_currentGridSize;
            shiftedData[newRow][col] = currentData[row][col];
        }
    }
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            m_drawingCanvas->paintCell(row, col, shiftedData[row][col]);
        }
    }
    saveUndoState();
}

void ColorPaletteWindow::shiftLeft() {
    saveUndoState();
    
    auto currentData = m_drawingCanvas->getColorIndices();
    std::vector<std::vector<int>> shiftedData(m_currentGridSize, std::vector<int>(m_currentGridSize, 0));
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            int newCol = (col - 1 + m_currentGridSize) % m_currentGridSize;
            shiftedData[row][newCol] = currentData[row][col];
        }
    }
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            m_drawingCanvas->paintCell(row, col, shiftedData[row][col]);
        }
    }
    saveUndoState();
}

void ColorPaletteWindow::shiftRight() {
    saveUndoState();
    
    auto currentData = m_drawingCanvas->getColorIndices();
    std::vector<std::vector<int>> shiftedData(m_currentGridSize, std::vector<int>(m_currentGridSize, 0));
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            int newCol = (col + 1) % m_currentGridSize;
            shiftedData[row][newCol] = currentData[row][col];
        }
    }
    
    for (int row = 0; row < m_currentGridSize; ++row) {
        for (int col = 0; col < m_currentGridSize; ++col) {
            m_drawingCanvas->paintCell(row, col, shiftedData[row][col]);
        }
    }
    saveUndoState();
}

// 座標からグリッドセルを特定（スタブ化）
void ColorPaletteWindow::getGridCellFromPosition(const QPoint &pos, int &row, int &col) {
    row = -1;
    col = -1;
    // DrawingCanvasで処理されるためスタブ化
}

// 大きなキャンバスのペイント処理（LargeCanvasViewerに移動済み）
void ColorPaletteWindow::paintLargeCanvas(QPaintEvent *event) {
    // LargeCanvasViewerが処理するため不要
    Q_UNUSED(event);
}

void ColorPaletteWindow::getLargeCellFromPosition(const QPoint &pos, int &row, int &col) {
    m_largeCanvasViewer->getCellFromPosition(pos, row, col);
}

// 8x8領域を選択（LargeCanvasViewerに移動済み）
void ColorPaletteWindow::selectLargeCanvasRegion(int startRow, int startCol) {
    m_largeCanvasViewer->selectRegion(startRow, startCol);
}

// 選択された領域を右上のキャンバスに表示
void ColorPaletteWindow::updateLargeCanvasView() {
    // LargeCanvasViewerに委譲
    m_largeCanvasViewer->updateView();
    updateCursorDisplay();
}

// 右側のセルから左側の大きなキャンバスに同期
void ColorPaletteWindow::syncToLargeCanvas(int smallRow, int smallCol, int colorIndex) {
    m_largeCanvasViewer->syncFromSmallCanvas(smallRow, smallCol, colorIndex, m_currentGridSize);
}

// 左側の大きなキャンバスから右側の描画キャンバスに同期
void ColorPaletteWindow::syncFromLargeCanvas(int largeRow, int largeCol) {
    // 選択された領域の座標を更新
    m_selectedLargeRow = largeRow;
    m_selectedLargeCol = largeCol;
    
    // LargeCanvasViewerから色データを取得
    const std::vector<std::vector<int>>& largeCanvasData = m_largeCanvasViewer->getColorIndices();
    
    // DrawingCanvasに同期
    m_drawingCanvas->syncFromLargeCanvas(largeCanvasData, largeRow, largeCol);
    
    // 表示を更新
    updateLargeCanvasView();
}

void ColorPaletteWindow::updateLargeCanvasDisplay() {
    m_largeCanvasViewer->updateDisplay();
}

// グリッドサイズを変更
bool ColorPaletteWindow::changeGridSize(int newSize) {
    if (newSize == m_currentGridSize) return true;
    
    m_currentGridSize = newSize;
    
    // DrawingCanvasとLargeCanvasViewerにサイズ変更を通知
    m_drawingCanvas->setGridSize(newSize);
    m_largeCanvasViewer->setGridSize(newSize);
    
    // 選択領域を8マス単位に調整し、新しいGrid Sizeが範囲内に収まるよう調整
    m_selectedLargeRow = (m_selectedLargeRow / 8) * 8;
    m_selectedLargeCol = (m_selectedLargeCol / 8) * 8;
    
    // 新しいGrid Sizeがキャンバス範囲を超えないよう調整
    if (m_selectedLargeRow + newSize > m_largeCanvasHeight) {
        m_selectedLargeRow = std::max(0, ((m_largeCanvasHeight - newSize) / 8) * 8);
    }
    if (m_selectedLargeCol + newSize > LARGE_WIDTH) {
        m_selectedLargeCol = std::max(0, ((LARGE_WIDTH - newSize) / 8) * 8);
    }
    
    // LargeCanvasViewerに新しい選択領域を通知
    m_largeCanvasViewer->selectRegion(m_selectedLargeRow, m_selectedLargeCol);
    
    // 表示を更新
    updateLargeCanvasView();
    updateLargeCanvasDisplay();
    
    return true;
}

// 大きなキャンバスの高さを変更
bool ColorPaletteWindow::changeLargeCanvasHeight(int newHeight) {
    if (newHeight == m_largeCanvasHeight) return true;
    
    // セーブ確認ダイアログを表示
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("Canvas Size Change Warning");
    msgBox.setText("Changing canvas size will clear all current content.");
    msgBox.setInformativeText("Do you want to save your work before changing the canvas size?");
    
    QPushButton *saveButton = msgBox.addButton("Save & Change", QMessageBox::AcceptRole);
    QPushButton *changeButton = msgBox.addButton("Change without Saving", QMessageBox::DestructiveRole);
    QPushButton *cancelButton = msgBox.addButton("Cancel", QMessageBox::RejectRole);
    
    msgBox.setDefaultButton(saveButton);
    msgBox.exec();
    
    if (msgBox.clickedButton() == cancelButton) {
        // キャンセル：変更しない
        return false;
    } else if (msgBox.clickedButton() == saveButton) {
        // セーブしてから変更（カラーファイル保存機能は削除済み）
    }
    // changeButtonの場合は保存せずに変更
    
    m_largeCanvasHeight = newHeight;
    
    // LargeCanvasViewerに通知
    m_largeCanvasViewer->setCanvasHeight(newHeight);
    
    // 選択領域を範囲内に調整（Grid Sizeに応じて）
    if (m_selectedLargeRow + m_currentGridSize > m_largeCanvasHeight) {
        m_selectedLargeRow = std::max(0, ((m_largeCanvasHeight - m_currentGridSize) / 8) * 8);
    }
    
    // 表示を更新
    updateLargeCanvasView();
    updateLargeCanvasDisplay();
    
    return true;
}

void ColorPaletteWindow::updateStatusDisplay() {
    if (!m_statusLabel) return;
    
    // 大きなキャンバスの選択領域の座標を8で割ってタイル座標に変換
    int tileX = m_selectedLargeCol / 8;
    int tileY = m_selectedLargeRow / 8;
    
    // 16進数変換（下に進むにつれて10の位、100の位が増える）
    int hexCoord = tileY * 16 + tileX;  // 16進数での座標値
    
    // パレット座標も追加
    int paletteRow = m_paletteManager->getCurrentPaletteRow();
    int paletteCol = m_paletteManager->getCurrentColorIndex();
    
    QString statusText = QString("カーソル座標: %1 (タイル:%2,%3) | パレット: %4行%5列")
                        .arg(hexCoord, 2, 16, QChar('0')).toUpper()
                        .arg(tileX, 1, 16, QChar('0')).toUpper()
                        .arg(tileY, 1, 16, QChar('0')).toUpper()
                        .arg(paletteRow)
                        .arg(paletteCol);
    
    // 状況メッセージがある場合は右詰めで追加
    if (!m_currentStatusMessage.isEmpty()) {
        int labelWidth = m_statusLabel->width();
        QFontMetrics fm(m_statusLabel->font());
        int leftTextWidth = fm.horizontalAdvance(statusText);
        int rightTextWidth = fm.horizontalAdvance(m_currentStatusMessage);
        int availableSpace = labelWidth - leftTextWidth - rightTextWidth;
        
        if (availableSpace > 20) {  // 十分なスペースがある場合
            int spacesNeeded = availableSpace / fm.horizontalAdvance(" ");
            QString spaces(spacesNeeded, ' ');
            statusText += spaces + m_currentStatusMessage;
        } else {
            statusText += " | " + m_currentStatusMessage;
        }
    }
    
    m_statusLabel->setText(statusText);
}

void ColorPaletteWindow::setStatusMessage(const QString& message) {
    m_currentStatusMessage = message;
    updateStatusDisplay();
    
    // 一時的なメッセージは3秒後に自動クリア
    if (!message.isEmpty()) {
        m_statusTimer->start(3000);
    } else {
        m_statusTimer->stop();
    }
}

void ColorPaletteWindow::keyPressEvent(QKeyEvent *event) {
    
    // スペースキーの状態管理を最初に行う
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat()) {
        m_spacePressed = true;
    }
    
    // 矢印キーの処理
    if (event->key() == Qt::Key_Left || event->key() == Qt::Key_Right || 
        event->key() == Qt::Key_Up || event->key() == Qt::Key_Down) {
        
        int dRow = 0, dCol = 0;
        if (event->key() == Qt::Key_Left) dCol = -1;
        else if (event->key() == Qt::Key_Right) dCol = 1;
        else if (event->key() == Qt::Key_Up) dRow = -1;
        else if (event->key() == Qt::Key_Down) dRow = 1;
        
        if (m_spacePressed) {
            moveCursor(dRow, dCol);
            paintCurrentCell();
        } else {
            moveCursor(dRow, dCol);
        }
        event->accept();
        return;
    }
    
    // スペースキーの描画処理
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat()) {
        // 直線・円・矩形モードでは点指定、その他では通常の描画
        if (m_drawingCanvas) {
            DrawingTools::DrawingMode mode = m_drawingCanvas->getDrawingMode();
            if (mode == DrawingTools::Line || mode == DrawingTools::Circle || mode == DrawingTools::Rectangle) {
                // カーソル位置で直線・円・矩形の点を指定
                m_drawingCanvas->handleSpaceKeyPress(m_cursorRow, m_cursorCol);
            } else {
                paintCurrentCell();
            }
        } else {
            paintCurrentCell();
        }
        event->accept();
        return;
    }
    
    QMainWindow::keyPressEvent(event);
}

void ColorPaletteWindow::keyReleaseEvent(QKeyEvent *event) {
    // スペースキーが離されたときの状態管理
    if (event->key() == Qt::Key_Space) {
        m_spacePressed = false;
    }
    
    QMainWindow::keyReleaseEvent(event);
}

void ColorPaletteWindow::moveCursor(int dRow, int dCol) {
    // カーソル位置を更新
    m_cursorRow = std::max(0, std::min(m_currentGridSize - 1, m_cursorRow + dRow));
    m_cursorCol = std::max(0, std::min(m_currentGridSize - 1, m_cursorCol + dCol));
    
    // カーソル表示を更新
    updateCursorDisplay();
    
    // 直線・円・矩形モードで描画中の場合、終了点を更新してプレビューを表示
    if (m_drawingCanvas) {
        DrawingTools::DrawingMode mode = m_drawingCanvas->getDrawingMode();
        if ((mode == DrawingTools::Line || mode == DrawingTools::Circle || mode == DrawingTools::Rectangle) && 
            m_drawingCanvas->isDrawingLine()) {
            m_drawingCanvas->updateLineEndPoint(m_cursorRow, m_cursorCol);
        }
    }
}
