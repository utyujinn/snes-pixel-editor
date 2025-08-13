#ifndef INPUTMANAGER_H
#define INPUTMANAGER_H

#include <QObject>
#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QWidget>

class InputManager : public QObject
{
    Q_OBJECT

public:
    explicit InputManager(QObject *parent = nullptr);
    
    // イベントフィルタ
    bool eventFilter(QObject *obj, QEvent *event) override;
    
    // 設定
    void setLargeCanvasWidget(QWidget *widget) { m_largeCanvasWidget = widget; }
    void setActiveWindow(QWidget *window) { m_activeWindow = window; }

signals:
    // キーボードイベント
    void largeCanvasMove(int dRow, int dCol);  // hjkl keys
    void smallCanvasMove(int dRow, int dCol);  // Arrow keys
    void smallCanvasMoveAndPaint(int dRow, int dCol);  // Space + Arrow keys
    void paletteMove(int dRow, int dCol);      // wasd keys
    void spacePressed();                       // Space key
    void cutRequested();                       // Ctrl+X
    void copyRequested();                      // Ctrl+C  
    void pasteRequested();                     // Ctrl+V
    
    // マウスイベント
    void largeCanvasClicked(int row, int col); // Large canvas click
    void largeCanvasPaintRequested();          // Large canvas paint event

private:
    QWidget *m_largeCanvasWidget = nullptr;
    QWidget *m_activeWindow = nullptr;
    bool m_spacePressed = false;  // スペースキーが押されているかどうか
};

#endif // INPUTMANAGER_H