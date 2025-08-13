#include "InputManager.h"
#include <QPaintEvent>

InputManager::InputManager(QObject *parent) : QObject(parent) {
}

bool InputManager::eventFilter(QObject *obj, QEvent *event) {
    // nullptrチェック
    if (!obj || !event) {
        return QObject::eventFilter(obj, event);
    }
    
    // キーイベントの処理
    if (m_activeWindow && m_activeWindow->isActiveWindow()) {
        if (event->type() == QEvent::KeyPress) {
            QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);
            
            // スペースキーの状態管理
            if (keyEvent->key() == Qt::Key_Space) {
                m_spacePressed = true;
            }
            
            switch(keyEvent->key()) {
            // hjkl で大きなキャンバスの選択枠を移動（リピート有効）
            case Qt::Key_H:
                emit largeCanvasMove(0, -1);
                return true;
            case Qt::Key_J:
                emit largeCanvasMove(1, 0);
                return true;
            case Qt::Key_K:
                emit largeCanvasMove(-1, 0);
                return true;
            case Qt::Key_L:
                emit largeCanvasMove(0, 1);
                return true;
            // wasdキーでパレット移動（リピート有効）
            case Qt::Key_A:
                emit paletteMove(0, -1);
                return true;
            case Qt::Key_S:
                emit paletteMove(1, 0);
                return true;
            case Qt::Key_W:
                    emit paletteMove(-1, 0);
                return true;
            case Qt::Key_D:
                emit paletteMove(0, 1);
                return true;
            // 矢印キーで右側キャンバスのカーソルを移動（リピート有効）
            case Qt::Key_Left:
                if (m_spacePressed) {
                    emit smallCanvasMoveAndPaint(0, -1);
                } else {
                    emit smallCanvasMove(0, -1);
                }
                return true;
            case Qt::Key_Down:
                if (m_spacePressed) {
                    emit smallCanvasMoveAndPaint(1, 0);
                } else {
                    emit smallCanvasMove(1, 0);
                }
                return true;
            case Qt::Key_Up:
                if (m_spacePressed) {
                    emit smallCanvasMoveAndPaint(-1, 0);
                } else {
                    emit smallCanvasMove(-1, 0);
                }
                return true;
            case Qt::Key_Right:
                if (m_spacePressed) {
                    emit smallCanvasMoveAndPaint(0, 1);
                } else {
                    emit smallCanvasMove(0, 1);
                }
                return true;
            // スペースキーは長押し有効
            case Qt::Key_Space:
                emit spacePressed();
                return true;
            // Ctrl+コピー&ペースト操作
            case Qt::Key_X:
                if (keyEvent->modifiers() & Qt::ControlModifier) {
                    emit cutRequested();
                    return true;
                }
                break;
            case Qt::Key_C:
                if (keyEvent->modifiers() & Qt::ControlModifier) {
                    emit copyRequested();
                    return true;
                }
                break;
            case Qt::Key_V:
                if (keyEvent->modifiers() & Qt::ControlModifier) {
                    emit pasteRequested();
                    return true;
                }
                break;
        }
        } else if (event->type() == QEvent::KeyRelease) {
            QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);
            
            // スペースキーが離されたときの状態管理
            if (keyEvent->key() == Qt::Key_Space) {
                m_spacePressed = false;
            }
        }
    }
    
    // 大きなキャンバスのペイントイベントを処理
    if (obj == m_largeCanvasWidget && event->type() == QEvent::Paint) {
        emit largeCanvasPaintRequested();
        return true;
    }
    
    // 大きなキャンバスのマウスクリックを処理（閲覧専用）
    if (obj == m_largeCanvasWidget && event->type() == QEvent::MouseButtonPress) {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
        if (mouseEvent->button() == Qt::LeftButton) {
            // 座標計算の詳細はColorPaletteWindowに任せる
            QPoint pos = mouseEvent->pos();
            emit largeCanvasClicked(pos.y(), pos.x());
        }
        return true;
    }
    
    return QObject::eventFilter(obj, event);
}