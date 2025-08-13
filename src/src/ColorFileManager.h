#ifndef COLORFILEMANAGER_H
#define COLORFILEMANAGER_H

#include <QColor>
#include <QString>
#include <vector>

class ColorFileManager
{
public:
    // カラーファイルを読み込み
    static bool loadColorFile(const QString& filePath, std::vector<std::vector<QColor>>& palettes);
    
    // カラーファイルを保存
    static bool saveColorFile(const QString& filePath, const std::vector<std::vector<QColor>>& palettes);
    
    // デフォルトパレットを生成
    static std::vector<std::vector<QColor>> generateDefaultPalettes();
    
    // 4BPP SNES/PC Engine形式でキャンバスデータを保存
    static bool saveTileData(const QString& filePath, const std::vector<std::vector<int>>& canvasData);
    
    // 4BPP SNES/PC Engine形式のキャンバスデータを読み込み
    static bool loadTileData(const QString& filePath, std::vector<std::vector<int>>& canvasData, int expectedWidth, int expectedHeight);
    
    // 4BPP SNES/PC Engine形式のキャンバスデータを読み込み（高さ自動調整）
    static bool loadTileDataAutoHeight(const QString& filePath, std::vector<std::vector<int>>& canvasData, int fixedWidth, int& actualHeight);
    
    // SNES 15bit BGRフォーマットでパレットを出力
    static bool saveSNESPalette(const QString& filePath, const std::vector<std::vector<QColor>>& palettes);
    
    // SNES 15bit BGRフォーマットのパレットを読み込み
    static bool loadSNESPalette(const QString& filePath, std::vector<std::vector<QColor>>& palettes);

private:
    // カラー文字列をQColorに変換
    static QColor parseColorString(const QString& colorStr);
    
    // QColorをカラー文字列に変換
    static QString colorToString(const QColor& color);
};

#endif // COLORFILEMANAGER_H