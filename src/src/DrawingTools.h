#ifndef DRAWINGTOOLS_H
#define DRAWINGTOOLS_H

#include <vector>
#include <utility>

class DrawingTools
{
public:
    // 描画モード
    enum DrawingMode {
        Normal,    // 通常描画モード
        Line,      // 直線描画モード
        Circle,    // 円描画モード
        FloodFill, // 塗りつぶしモード
        Rectangle, // 矩形描画モード
        Stamp      // スタンプモード
    };

    // ブレゼンハムのアルゴリズムで直線上のピクセルを取得
    static std::vector<std::pair<int, int>> getLinePixels(int startRow, int startCol, int endRow, int endCol);
    
    // ブレゼンハムの円描画アルゴリズムで円周上のピクセルを取得
    static std::vector<std::pair<int, int>> getCirclePixels(int centerRow, int centerCol, int radius);
    
    // 正方形の対角2点から円周上のピクセルを取得
    static std::vector<std::pair<int, int>> getCirclePixelsFromBounds(int startRow, int startCol, int endRow, int endCol);
    
    // 矩形の輪郭線上のピクセルを取得
    static std::vector<std::pair<int, int>> getRectanglePixels(int startRow, int startCol, int endRow, int endCol);
};

#endif // DRAWINGTOOLS_H