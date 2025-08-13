#include "PaletteManager.h"
#include "ColorEditDialog.h"
#include <QVBoxLayout>
#include <QGridLayout>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QApplication>
#include <QPainter>
#include <QFont>

// ColorButtonクラスの実装
ColorButton::ColorButton(int colorIndex, QWidget *parent) 
    : QPushButton(parent), m_colorIndex(colorIndex), m_buttonColor(Qt::black), m_isSelected(false) {
    setFixedSize(16, 16);
}

void ColorButton::setColorIndex(int index) {
    m_colorIndex = index;
    update();
}

void ColorButton::setButtonColor(const QColor &color) {
    m_buttonColor = color;
    update();
}

void ColorButton::setSelected(bool selected) {
    m_isSelected = selected;
    update();
}

void ColorButton::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // 背景色を描画
    painter.fillRect(rect(), m_buttonColor);
    
    // 選択中の色のみ16進数テキストを描画
    if (m_isSelected) {
        QString hexText = QString::number(m_colorIndex, 16).toUpper();
        
        // テキストの色を背景色に応じて決定（明度に基づく）
        int brightness = (m_buttonColor.red() * 299 + m_buttonColor.green() * 587 + m_buttonColor.blue() * 114) / 1000;
        QColor textColor = (brightness > 128) ? Qt::black : Qt::white;
        
        painter.setPen(textColor);
        QFont font = painter.font();
        font.setPixelSize(10);  // 小さいフォントサイズ
        font.setBold(true);
        painter.setFont(font);
        
        painter.drawText(rect(), Qt::AlignCenter, hexText);
    }
    
    // 境界線を描画（親クラスの境界線処理）
    if (isDown()) {
        painter.setPen(QPen(Qt::gray, 1));
        painter.drawRect(rect().adjusted(0, 0, -1, -1));
    }
}

PaletteManager::PaletteManager(QWidget *parent) : QWidget(parent) {
    // レイアウト作成
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    
    // キーボードフォーカスを有効にする
    setFocusPolicy(Qt::StrongFocus);
    
    createPaletteUI();
    mainLayout->addWidget(m_paletteScrollArea);
}

void PaletteManager::setPalettes(const std::vector<std::vector<QColor>>& palettes) {
    m_allPalettes = palettes;
    updateButtonColors();
    emit paletteChanged(m_allPalettes);
}

void PaletteManager::setCurrentPaletteRow(int row) {
    if (row >= 0 && row < 16) {
        m_currentPaletteRow = row;
        updatePaletteDisplay();
    }
}

void PaletteManager::setCurrentColorIndex(int index) {
    if (index >= 0 && index < 16) {
        m_currentColorIndex = index;
        updatePaletteDisplay();
    }
}

void PaletteManager::createPaletteUI() {
    // スクロール可能なカラーパレット（8行×16列、16パレット分）
    m_paletteScrollArea = new QScrollArea;
    m_paletteScrollArea->setMaximumHeight(180);  // 20pxマス×8行+余白
    m_paletteScrollArea->setWidgetResizable(false);  // サイズ固定
    m_paletteScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);  // 横スクロール無効
    m_paletteScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);   // 縦スクロールのみ
    // スクロールバーが外側に出るようにスクロールエリアを少し大きくする
    m_paletteScrollArea->setFixedWidth(PALETTE_WIDTH + 20);  // パレット幅+スクロールバー分
    
    m_paletteWidget = new QWidget;
    m_paletteWidget->setFixedWidth(PALETTE_WIDTH);
    
    // 16パレット×16色のグリッドレイアウト
    QGridLayout *paletteLayout = new QGridLayout(m_paletteWidget);
    paletteLayout->setSpacing(0);
    paletteLayout->setContentsMargins(5, 5, 5, 5);
    
    // 選択中パレットを囲む赤い枠線
    m_selectedPaletteFrame = new QFrame;
    m_selectedPaletteFrame->setStyleSheet("QFrame { border: 3px solid red; background: transparent; }");
    m_selectedPaletteFrame->setFixedSize(PALETTE_WIDTH - 10, 16);  // パレット行のサイズに合わせる
    m_selectedPaletteFrame->setAttribute(Qt::WA_TransparentForMouseEvents);  // マウスイベントを透過
    
    // 16×16のカラーボタンを生成
    m_colorButtons.resize(16);
    for (int paletteIdx = 0; paletteIdx < 16; ++paletteIdx) {
        m_colorButtons[paletteIdx].resize(16);
        for (int colorIdx = 0; colorIdx < 16; ++colorIdx) {
            ColorButton *button = new ColorButton(colorIdx);
            button->setProperty("paletteIndex", paletteIdx);
            button->setProperty("colorIndex", colorIdx);
            
            // 右クリックコンテキストメニューを有効化
            button->setContextMenuPolicy(Qt::CustomContextMenu);
            
            // シグナル接続
            connect(button, &ColorButton::clicked, this, &PaletteManager::onColorButtonClicked);
            connect(button, &ColorButton::customContextMenuRequested, this, 
                    [this, button](const QPoint &pos) {
                        Q_UNUSED(pos);
                        onColorButtonRightClicked(button);
                    });
            
            // バックアップとしてイベントフィルタも設定
            button->installEventFilter(this);
            
            m_colorButtons[paletteIdx][colorIdx] = button;
            paletteLayout->addWidget(button, paletteIdx, colorIdx);
        }
    }
    
    // パレットの総高さを設定
    int totalHeight = 16 * 16 + 10;  // 16行×16px + マージン
    m_paletteWidget->setFixedHeight(totalHeight);
    
    // 枠線をパレットウィジェットの子として追加
    m_selectedPaletteFrame->setParent(m_paletteWidget);
    updateFramePosition();  // 初期位置を設定
    
    m_paletteScrollArea->setWidget(m_paletteWidget);
}

void PaletteManager::updateButtonColors() {
    // 配列サイズチェック
    if (m_colorButtons.size() < 16 || m_allPalettes.size() < 16) {
        return;
    }
    
    for (int paletteIdx = 0; paletteIdx < 16; ++paletteIdx) {
        // 各行のサイズチェック
        if (paletteIdx >= m_colorButtons.size() || m_colorButtons[paletteIdx].size() < 16 ||
            paletteIdx >= m_allPalettes.size() || m_allPalettes[paletteIdx].size() < 16) {
            continue;
        }
        
        for (int colorIdx = 0; colorIdx < 16; ++colorIdx) {
            if (colorIdx >= m_colorButtons[paletteIdx].size() || 
                colorIdx >= m_allPalettes[paletteIdx].size()) {
                continue;
            }
            
            ColorButton *button = m_colorButtons[paletteIdx][colorIdx];
            if (!button) continue;  // nullptrチェック
            
            const QColor &color = m_allPalettes[paletteIdx][colorIdx];
            
            // ColorButtonに色を設定
            button->setButtonColor(color);
            
            // 選択中の色のみ16進数表示とスタイル設定
            bool isSelected = (paletteIdx == m_currentPaletteRow && colorIdx == m_currentColorIndex);
            button->setSelected(isSelected);
            
            if (isSelected) {
                button->setStyleSheet("ColorButton { border: 2px solid white; }");
            } else {
                button->setStyleSheet("ColorButton { border: 1px solid #333; }");
            }
        }
    }
}

void PaletteManager::updatePaletteDisplay() {
    updateButtonColors();
    updateFramePosition();
    
    // 選択されたパレット行が表示されるようにスクロール
    if (m_currentPaletteRow >= 0 && m_currentPaletteRow < 16 && 
        m_currentPaletteRow < m_colorButtons.size() && 
        m_colorButtons[m_currentPaletteRow].size() > 0) {
        
        QPushButton *targetButton = m_colorButtons[m_currentPaletteRow][0];
        if (targetButton) {
            m_paletteScrollArea->ensureWidgetVisible(targetButton);
        }
    }
}

void PaletteManager::updateFramePosition() {
    // 選択中パレット行の位置に枠線を移動
    int frameY = 5 + m_currentPaletteRow * 16;  // マージン5px + 行×16px
    m_selectedPaletteFrame->move(5, frameY);
    m_selectedPaletteFrame->show();
}

void PaletteManager::onColorButtonClicked() {
    ColorButton *button = qobject_cast<ColorButton*>(sender());
    if (!button) return;
    
    bool ok1, ok2;
    int paletteIdx = button->property("paletteIndex").toInt(&ok1);
    int colorIdx = button->property("colorIndex").toInt(&ok2);
    
    if (ok1 && ok2 && paletteIdx >= 0 && paletteIdx < 16 && colorIdx >= 0 && colorIdx < 16) {
        m_currentPaletteRow = paletteIdx;
        m_currentColorIndex = colorIdx;
        
        updatePaletteDisplay();
        emit colorSelected(paletteIdx, colorIdx);
    }
}

void PaletteManager::onColorButtonRightClicked(const QPoint &pos) {
    ColorButton *button = qobject_cast<ColorButton*>(sender());
    if (!button) return;
    onColorButtonRightClicked(button);
}

void PaletteManager::onColorButtonRightClicked(ColorButton *button) {
    if (!button) return;
    
    bool ok1, ok2;
    int paletteIdx = button->property("paletteIndex").toInt(&ok1);
    int colorIdx = button->property("colorIndex").toInt(&ok2);
    
    if (ok1 && ok2 && paletteIdx >= 0 && paletteIdx < 16 && colorIdx >= 0 && colorIdx < 16 &&
        paletteIdx < m_allPalettes.size() && colorIdx < m_allPalettes[paletteIdx].size()) {
        
        // 色編集ダイアログを表示
        QColor currentColor = m_allPalettes[paletteIdx][colorIdx];
        ColorEditDialog dialog(currentColor, this);
        
        if (dialog.exec() == QDialog::Accepted) {
            QColor newColor = dialog.getColor();
            m_allPalettes[paletteIdx][colorIdx] = newColor;
            updateButtonColors();
            emit paletteChanged(m_allPalettes);
        }
    }
}

bool PaletteManager::eventFilter(QObject *obj, QEvent *event) {
    if (event->type() == QEvent::MouseButtonPress) {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
        if (mouseEvent && mouseEvent->button() == Qt::RightButton) {
            ColorButton *button = qobject_cast<ColorButton*>(obj);
            if (button) {
                onColorButtonRightClicked(button);
                return true;
            }
        }
    }
    
    return QWidget::eventFilter(obj, event);
}

void PaletteManager::keyPressEvent(QKeyEvent *event) {
    // パレット移動はInputManagerで処理するため、ここでは何もしない
    QWidget::keyPressEvent(event);
}

void PaletteManager::navigatePalette(int dRow, int dCol) {
    int newPaletteRow = m_currentPaletteRow + dRow;
    int newColorIndex = m_currentColorIndex + dCol;
    
    // パレット行の境界チェック
    if (newPaletteRow < 0) newPaletteRow = 0;
    if (newPaletteRow >= 16) newPaletteRow = 15;
    
    // 色インデックスの境界チェック
    if (newColorIndex < 0) newColorIndex = 0;
    if (newColorIndex >= 16) newColorIndex = 15;
    
    // 新しい位置に移動
    if (newPaletteRow != m_currentPaletteRow || newColorIndex != m_currentColorIndex) {
        m_currentPaletteRow = newPaletteRow;
        m_currentColorIndex = newColorIndex;
        
        updatePaletteDisplay();
        emit colorSelected(m_currentPaletteRow, m_currentColorIndex);
    }
}