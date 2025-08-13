#include "DrawingTools.h"
#include <set>
#include <cmath>
#include <algorithm>

// ブレゼンハムのアルゴリズムで直線上のピクセルを取得
std::vector<std::pair<int, int>> DrawingTools::getLinePixels(int startRow, int startCol, int endRow, int endCol) {
    std::vector<std::pair<int, int>> pixels;
    
    int dx = abs(endCol - startCol);
    int dy = abs(endRow - startRow);
    int x0 = startCol, y0 = startRow;
    int x1 = endCol, y1 = endRow;
    
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    
    int x = x0, y = y0;
    
    while (true) {
        pixels.push_back({y, x});
        
        if (x == x1 && y == y1) break;
        
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x += sx;
        }
        if (e2 < dx) {
            err += dx;
            y += sy;
        }
    }
    
    return pixels;
}

std::vector<std::pair<int, int>> DrawingTools::getCirclePixels(int centerRow, int centerCol, int radius) {
    if (radius < 0) {
        return {}; // 半径が負の場合は空
    }
    if (radius == 0) {
        return {{centerRow, centerCol}}; // 半径0は中心点のみ
    }

    // std::set を使って重複ピクセルを自動的に排除
    std::set<std::pair<int, int>> uniquePixels;
    int x = radius;
    int y = 0;
    int err = 1 - radius; // 決定変数 (p = 5/4 - r を整数演算で扱う)

    // 8方向の対称性を利用して点をプロット
    while (x >= y) {
        uniquePixels.insert({centerRow + y, centerCol + x});
        uniquePixels.insert({centerRow - y, centerCol + x});
        uniquePixels.insert({centerRow + y, centerCol - x});
        uniquePixels.insert({centerRow - y, centerCol - x});
        uniquePixels.insert({centerRow + x, centerCol + y});
        uniquePixels.insert({centerRow - x, centerCol + y});
        uniquePixels.insert({centerRow + x, centerCol - y});
        uniquePixels.insert({centerRow - x, centerCol - y});

        y++;
        if (err <= 0) {
            // E (East) を選択
            err += 2 * y + 1;
        } else {
            // SE (South-East) を選択
            x--;
            err += 2 * (y - x) + 1;
        }
    }

    // set から vector に変換して返す
    return std::vector<std::pair<int, int>>(uniquePixels.begin(), uniquePixels.end());
}


/**
 * 矩形に内接する楕円を描画する関数
 * ミッドポイント楕円アルゴリズムを使用して全面的に書き換え
 */
std::vector<std::pair<int, int>> DrawingTools::getCirclePixelsFromBounds(int startRow, int startCol, int endRow, int endCol) {
    // 境界を正規化
    int minRow = std::min(startRow, endRow);
    int maxRow = std::max(startRow, endRow);
    int minCol = std::min(startCol, endCol);
    int maxCol = std::max(startCol, endCol);

    // 楕円の半径と中心を計算
    // ❗【修正点】半径を浮動小数点で計算し、四捨五入することで偶数長の辺に対応
    long long rx = round((maxCol - minCol) / 2.0);
    long long ry = round((maxRow - minRow) / 2.0);
    float centerX = (minCol + maxCol) / 2.0f;
    float centerY = (minRow + maxRow) / 2.0f;

    // 特殊ケース: 点または線
    if (rx == 0 && ry == 0) {
        return {{static_cast<int>(round(centerY)), static_cast<int>(round(centerX))}};
    }
    if (rx == 0) { // 垂直線
        std::vector<std::pair<int, int>> pixels;
        int cx = static_cast<int>(round(centerX));
        for (int r = minRow; r <= maxRow; ++r) pixels.push_back({r, cx});
        return pixels;
    }
    if (ry == 0) { // 水平線
        std::vector<std::pair<int, int>> pixels;
        int cy = static_cast<int>(round(centerY));
        for (int c = minCol; c <= maxCol; ++c) pixels.push_back({cy, c});
        return pixels;
    }

    std::set<std::pair<int, int>> uniquePixels;
    long long rx2 = rx * rx;
    long long ry2 = ry * ry;
    long long twoRx2 = 2 * rx2;
    long long twoRy2 = 2 * ry2;

    // 4方向の対称性を利用して点をプロットするヘルパー関数
    auto plot_points = [&](long long x, long long y) {
        uniquePixels.insert({static_cast<int>(round(centerY + y)), static_cast<int>(round(centerX + x))});
        uniquePixels.insert({static_cast<int>(round(centerY + y)), static_cast<int>(round(centerX - x))});
        uniquePixels.insert({static_cast<int>(round(centerY - y)), static_cast<int>(round(centerX + x))});
        uniquePixels.insert({static_cast<int>(round(centerY - y)), static_cast<int>(round(centerX - x))});
    };

    // Region 1 (傾きが -1 より大きい部分)
    long long x = 0;
    long long y = ry;
    long long p = round(ry2 - rx2 * ry + 0.25 * rx2);
    while (twoRy2 * x <= twoRx2 * y) {
        plot_points(x, y);
        x++;
        if (p < 0) {
            p += twoRy2 * x + ry2;
        } else {
            y--;
            p += twoRy2 * x + ry2 - twoRx2 * y;
        }
    }

    // Region 2 (傾きが -1 以下の部分)
    p = round(ry2 * (x + 0.5) * (x + 0.5) + rx2 * (y - 1) * (y - 1) - rx2 * ry2);
    while (y >= 0) {
        plot_points(x, y);
        y--;
        if (p > 0) {
            p += rx2 - twoRx2 * y;
        } else {
            x++;
            p += twoRy2 * x - twoRx2 * y + rx2;
        }
    }

    return std::vector<std::pair<int, int>>(uniquePixels.begin(), uniquePixels.end());
}

// 矩形の輪郭線上のピクセルを取得
std::vector<std::pair<int, int>> DrawingTools::getRectanglePixels(int startRow, int startCol, int endRow, int endCol) {
    std::vector<std::pair<int, int>> pixels;
    
    // 座標を正規化（左上と右下を確定）
    int minRow = std::min(startRow, endRow);
    int maxRow = std::max(startRow, endRow);
    int minCol = std::min(startCol, endCol);
    int maxCol = std::max(startCol, endCol);
    
    // 矩形の4つの辺を描画
    // 上辺
    for (int col = minCol; col <= maxCol; ++col) {
        pixels.push_back({minRow, col});
    }
    
    // 下辺
    if (minRow != maxRow) {
        for (int col = minCol; col <= maxCol; ++col) {
            pixels.push_back({maxRow, col});
        }
    }
    
    // 左辺（上下の角は既に描画済みなので除外）
    for (int row = minRow + 1; row < maxRow; ++row) {
        pixels.push_back({row, minCol});
    }
    
    // 右辺（上下の角は既に描画済みなので除外）
    if (minCol != maxCol) {
        for (int row = minRow + 1; row < maxRow; ++row) {
            pixels.push_back({row, maxCol});
        }
    }
    
    return pixels;
}