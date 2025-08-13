#include "ColorFileManager.h"
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QDebug>
#include <QDataStream>
#include <cstring>

bool ColorFileManager::loadColorFile(const QString& filePath, std::vector<std::vector<QColor>>& palettes) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "Failed to open file for reading:" << filePath;
        return false;
    }
    
    QTextStream in(&file);
    palettes.clear();
    palettes.resize(16);
    for (auto& palette : palettes) {
        palette.resize(16);
    }
    
    int paletteIndex = 0;
    int colorIndex = 0;
    
    while (!in.atEnd() && paletteIndex < 16) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith("#")) {
            continue; // 空行やコメント行をスキップ
        }
        
        QColor color = parseColorString(line);
        if (color.isValid()) {
            palettes[paletteIndex][colorIndex] = color;
            colorIndex++;
            
            if (colorIndex >= 16) {
                colorIndex = 0;
                paletteIndex++;
            }
        }
    }
    
    file.close();
    return true;
}

bool ColorFileManager::saveColorFile(const QString& filePath, const std::vector<std::vector<QColor>>& palettes) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qDebug() << "Failed to open file for writing:" << filePath;
        return false;
    }
    
    QTextStream out(&file);
    out << "# Color Palette File" << Qt::endl;
    out << "# Format: R,G,B or #RRGGBB" << Qt::endl;
    out << Qt::endl;
    
    for (size_t paletteIdx = 0; paletteIdx < palettes.size() && paletteIdx < 16; ++paletteIdx) {
        out << "# Palette " << (paletteIdx + 1) << Qt::endl;
        for (size_t colorIdx = 0; colorIdx < palettes[paletteIdx].size() && colorIdx < 16; ++colorIdx) {
            const QColor& color = palettes[paletteIdx][colorIdx];
            out << colorToString(color) << Qt::endl;
        }
        out << Qt::endl;
    }
    
    file.close();
    return true;
}

std::vector<std::vector<QColor>> ColorFileManager::generateDefaultPalettes() {
    std::vector<std::vector<QColor>> palettes(16);
    for (auto& palette : palettes) {
        palette.resize(16);
    }
    
    // パレット0: 基本色
    palettes[0][0] = QColor(0, 0, 0);         // 黒
    palettes[0][1] = QColor(128, 128, 128);   // 灰色
    palettes[0][2] = QColor(255, 255, 255);   // 白
    palettes[0][3] = QColor(255, 0, 0);       // 赤
    palettes[0][4] = QColor(0, 255, 0);       // 緑
    palettes[0][5] = QColor(0, 0, 255);       // 青
    palettes[0][6] = QColor(255, 255, 0);     // 黄
    palettes[0][7] = QColor(255, 0, 255);     // マゼンタ
    palettes[0][8] = QColor(0, 255, 255);     // シアン
    palettes[0][9] = QColor(128, 0, 0);       // 暗赤
    palettes[0][10] = QColor(0, 128, 0);      // 暗緑
    palettes[0][11] = QColor(0, 0, 128);      // 暗青
    palettes[0][12] = QColor(128, 128, 0);    // 暗黄
    palettes[0][13] = QColor(128, 0, 128);    // 暗マゼンタ
    palettes[0][14] = QColor(0, 128, 128);    // 暗シアン
    palettes[0][15] = QColor(64, 64, 64);     // 暗灰色
    
    // パレット1: 暖色系
    palettes[1][0] = QColor(255, 228, 196);   // ベージュ
    palettes[1][1] = QColor(255, 218, 185);   // ピーチ
    palettes[1][2] = QColor(255, 192, 203);   // ピンク
    palettes[1][3] = QColor(255, 160, 122);   // サーモン
    palettes[1][4] = QColor(255, 140, 0);     // オレンジ
    palettes[1][5] = QColor(255, 69, 0);      // 赤オレンジ
    palettes[1][6] = QColor(220, 20, 60);     // クリムゾン
    palettes[1][7] = QColor(178, 34, 34);     // 赤茶
    palettes[1][8] = QColor(139, 69, 19);     // 茶色
    palettes[1][9] = QColor(160, 82, 45);     // 黄土色
    palettes[1][10] = QColor(210, 180, 140);  // タン
    palettes[1][11] = QColor(222, 184, 135);  // バーリーウッド
    palettes[1][12] = QColor(245, 245, 220);  // ベージュ
    palettes[1][13] = QColor(250, 240, 230);  // リネン
    palettes[1][14] = QColor(255, 248, 220);  // コーンシルク
    palettes[1][15] = QColor(255, 255, 240);  // アイボリー
    
    // パレット2: 寒色系
    palettes[2][0] = QColor(240, 248, 255);   // アリスブルー
    palettes[2][1] = QColor(230, 230, 250);   // ラベンダー
    palettes[2][2] = QColor(176, 196, 222);   // ライトスチールブルー
    palettes[2][3] = QColor(135, 206, 235);   // スカイブルー
    palettes[2][4] = QColor(70, 130, 180);    // スチールブルー
    palettes[2][5] = QColor(0, 191, 255);     // ディープスカイブルー
    palettes[2][6] = QColor(30, 144, 255);    // ドッジャーブルー
    palettes[2][7] = QColor(0, 0, 205);       // ミディアムブルー
    palettes[2][8] = QColor(0, 0, 139);       // ダークブルー
    palettes[2][9] = QColor(25, 25, 112);     // ミッドナイトブルー
    palettes[2][10] = QColor(72, 61, 139);    // ダークスレートブルー
    palettes[2][11] = QColor(106, 90, 205);   // スレートブルー
    palettes[2][12] = QColor(123, 104, 238);  // ミディアムスレートブルー
    palettes[2][13] = QColor(147, 112, 219);  // ミディアムパープル
    palettes[2][14] = QColor(138, 43, 226);   // ブルーバイオレット
    palettes[2][15] = QColor(148, 0, 211);    // ダークバイオレット
    
    // 残りのパレット3-15も基本色で初期化
    for (int i = 3; i < 16; ++i) {
        for (int j = 0; j < 16; ++j) {
            int hue = (i * 30 + j * 15) % 360;  // 色相を変化
            int saturation = 200;                // 彩度
            int value = 200;                     // 明度
            palettes[i][j] = QColor::fromHsv(hue, saturation, value);
        }
    }
    
    return palettes;
}

QColor ColorFileManager::parseColorString(const QString& colorStr) {
    QString trimmed = colorStr.trimmed();
    
    // #RRGGBB 形式
    if (trimmed.startsWith("#") && trimmed.length() == 7) {
        return QColor(trimmed);
    }
    
    // R,G,B 形式
    QRegularExpression rgbRegex("^(\\d+),\\s*(\\d+),\\s*(\\d+)$");
    QRegularExpressionMatch match = rgbRegex.match(trimmed);
    if (match.hasMatch()) {
        int r = match.captured(1).toInt();
        int g = match.captured(2).toInt();
        int b = match.captured(3).toInt();
        
        if (r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255) {
            return QColor(r, g, b);
        }
    }
    
    // 無効な形式
    return QColor();
}

QString ColorFileManager::colorToString(const QColor& color) {
    return QString("%1,%2,%3").arg(color.red()).arg(color.green()).arg(color.blue());
}

bool ColorFileManager::saveTileData(const QString& filePath, const std::vector<std::vector<int>>& canvasData) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qDebug() << "Failed to open file for writing:" << filePath;
        return false;
    }
    
    QDataStream stream(&file);
    stream.setByteOrder(QDataStream::LittleEndian);
    
    int height = canvasData.size();
    int width = (height > 0) ? canvasData[0].size() : 0;
    
    qDebug() << "Saving tile data - Canvas size:" << width << "x" << height;
    
    int tilesX = (width + 7) / 8;   // 8で割って切り上げ
    int tilesY = (height + 7) / 8;  // 8で割って切り上げ
    int totalTiles = tilesX * tilesY;
    qint64 expectedFileSize = totalTiles * 32;
    
    qDebug() << "Tiles:" << tilesX << "x" << tilesY << "= total:" << totalTiles;
    qDebug() << "Expected file size:" << expectedFileSize << "bytes";
    
    // 8x8タイルごとに処理
    for (int tileY = 0; tileY < tilesY * 8; tileY += 8) {
        for (int tileX = 0; tileX < tilesX * 8; tileX += 8) {
            // 8x8タイル内の各ピクセルデータを4bitに変換
            quint8 tileData[32]; // 32バイト = 8x8x4bits
            memset(tileData, 0, sizeof(tileData));
            
            // ビットプレーン1と2を最初に格納
            for (int row = 0; row < 8; row++) {
                quint8 bp1 = 0, bp2 = 0;
                for (int col = 0; col < 8; col++) {
                    int y = tileY + row;
                    int x = tileX + col;
                    
                    int colorIndex = 0;
                    if (y < height && x < width && y < canvasData.size() && x < canvasData[y].size()) {
                        colorIndex = canvasData[y][x];
                        if (colorIndex < 0) colorIndex = 0;
                        if (colorIndex > 15) colorIndex = 15;
                    }
                    
                    // ビットプレーン1 (bit 0)
                    if (colorIndex & 1) bp1 |= (0x80 >> col);
                    // ビットプレーン2 (bit 1)  
                    if (colorIndex & 2) bp2 |= (0x80 >> col);
                }
                tileData[row * 2] = bp1;
                tileData[row * 2 + 1] = bp2;
            }
            
            // ビットプレーン3と4を次に格納
            for (int row = 0; row < 8; row++) {
                quint8 bp3 = 0, bp4 = 0;
                for (int col = 0; col < 8; col++) {
                    int y = tileY + row;
                    int x = tileX + col;
                    
                    int colorIndex = 0;
                    if (y < height && x < width && y < canvasData.size() && x < canvasData[y].size()) {
                        colorIndex = canvasData[y][x];
                        if (colorIndex < 0) colorIndex = 0;
                        if (colorIndex > 15) colorIndex = 15;
                    }
                    
                    // ビットプレーン3 (bit 2)
                    if (colorIndex & 4) bp3 |= (0x80 >> col);
                    // ビットプレーン4 (bit 3)
                    if (colorIndex & 8) bp4 |= (0x80 >> col);
                }
                tileData[16 + row * 2] = bp3;
                tileData[16 + row * 2 + 1] = bp4;
            }
            
            // タイルデータをファイルに書き込み
            stream.writeRawData(reinterpret_cast<const char*>(tileData), 32);
        }
    }
    
    file.close();
    return true;
}

bool ColorFileManager::loadTileData(const QString& filePath, std::vector<std::vector<int>>& canvasData, int expectedWidth, int expectedHeight) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "Failed to open file for reading:" << filePath;
        return false;
    }
    
    qDebug() << "Loading tile data - Expected size:" << expectedWidth << "x" << expectedHeight;
    qDebug() << "File size:" << file.size() << "bytes";
    
    // 期待されるファイルサイズをチェック
    int expectedTilesX = (expectedWidth + 7) / 8;  // 8で割って切り上げ
    int expectedTilesY = (expectedHeight + 7) / 8; // 8で割って切り上げ
    qint64 expectedFileSize = expectedTilesX * expectedTilesY * 32;
    
    qDebug() << "Expected tiles:" << expectedTilesX << "x" << expectedTilesY << "= total:" << (expectedTilesX * expectedTilesY);
    qDebug() << "Expected file size:" << expectedFileSize << "bytes";
    
    if (file.size() < expectedFileSize) {
        qDebug() << "File too small - expected at least" << expectedFileSize << "bytes, got" << file.size();
        return false;
    }
    
    QDataStream stream(&file);
    stream.setByteOrder(QDataStream::LittleEndian);
    
    // キャンバスデータを初期化
    canvasData.clear();
    canvasData.resize(expectedHeight);
    for (int y = 0; y < expectedHeight; ++y) {
        canvasData[y].resize(expectedWidth, 0);
    }
    
    // 8x8タイルごとに読み込み（タイル単位でループ）
    for (int tileY = 0; tileY < expectedTilesY * 8; tileY += 8) {
        for (int tileX = 0; tileX < expectedTilesX * 8; tileX += 8) {
            quint8 tileData[32];
            int bytesRead = stream.readRawData(reinterpret_cast<char*>(tileData), 32);
            
            if (bytesRead != 32) {
                qDebug() << "Unexpected end of file while reading tile data";
                return false;
            }
            
            // ビットプレーンデータからピクセル値を復元
            for (int row = 0; row < 8; row++) {
                for (int col = 0; col < 8; col++) {
                    int y = tileY + row;
                    int x = tileX + col;
                    
                    if (y >= expectedHeight || x >= expectedWidth) continue;
                    
                    int colorIndex = 0;
                    
                    // ビットプレーン1 (bit 0)
                    if (tileData[row * 2] & (0x80 >> col)) colorIndex |= 1;
                    // ビットプレーン2 (bit 1)
                    if (tileData[row * 2 + 1] & (0x80 >> col)) colorIndex |= 2;
                    // ビットプレーン3 (bit 2)
                    if (tileData[16 + row * 2] & (0x80 >> col)) colorIndex |= 4;
                    // ビットプレーン4 (bit 3)
                    if (tileData[16 + row * 2 + 1] & (0x80 >> col)) colorIndex |= 8;
                    
                    canvasData[y][x] = colorIndex;
                }
            }
        }
    }
    
    file.close();
    return true;
}

bool ColorFileManager::loadTileDataAutoHeight(const QString& filePath, std::vector<std::vector<int>>& canvasData, int fixedWidth, int& actualHeight) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "Failed to open file for reading:" << filePath;
        return false;
    }
    
    qint64 fileSize = file.size();
    qDebug() << "Auto-height load - File size:" << fileSize << "bytes, Fixed width:" << fixedWidth;
    
    // 固定幅（128）のタイル数を計算
    int tilesX = (fixedWidth + 7) / 8;  // 128 -> 16タイル
    int bytesPerTileRow = tilesX * 32;  // 1行分のタイルデータサイズ
    
    // ファイルサイズから高さを計算
    if (fileSize % bytesPerTileRow != 0) {
        qDebug() << "Invalid file size - not divisible by tile row size (" << bytesPerTileRow << ")";
        return false;
    }
    
    int tilesY = fileSize / bytesPerTileRow;
    actualHeight = tilesY * 8;  // タイル数×8ピクセル = 実際の高さ
    
    // 高さを64の倍数に丸める（UIの制約に合わせる）
    actualHeight = ((actualHeight + 63) / 64) * 64;
    
    qDebug() << "Calculated height from file:" << (tilesY * 8) << ", adjusted to:" << actualHeight;
    qDebug() << "Tiles:" << tilesX << "x" << tilesY;
    
    file.close();
    
    // 計算した高さで通常のloadTileDataを呼び出し
    return loadTileData(filePath, canvasData, fixedWidth, actualHeight);
}

bool ColorFileManager::saveSNESPalette(const QString& filePath, const std::vector<std::vector<QColor>>& palettes) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qDebug() << "Failed to open file for writing:" << filePath;
        return false;
    }
    
    QDataStream stream(&file);
    stream.setByteOrder(QDataStream::LittleEndian);
    
    qDebug() << "Saving SNES 15bit BGR palette - Palettes:" << palettes.size();
    
    // 各パレットの16色を出力
    for (int paletteIdx = 0; paletteIdx < palettes.size() && paletteIdx < 16; ++paletteIdx) {
        const auto& palette = palettes[paletteIdx];
        
        qDebug() << "Processing palette" << paletteIdx << "with" << palette.size() << "colors";
        
        for (int colorIdx = 0; colorIdx < 16; ++colorIdx) {
            QColor color;
            if (colorIdx < palette.size()) {
                color = palette[colorIdx];
            } else {
                color = QColor(0, 0, 0); // デフォルトは黒
            }
            
            // RGB (8bit each) から BGR (5bit each) に変換
            int r8 = color.red();   // 0-255
            int g8 = color.green(); // 0-255
            int b8 = color.blue();  // 0-255
            
            // 8bit -> 5bit 変換 (0-255 -> 0-31)
            int r5 = (r8 * 31 + 127) / 255;  // 四捨五入
            int g5 = (g8 * 31 + 127) / 255;
            int b5 = (b8 * 31 + 127) / 255;
            
            // 範囲チェック
            r5 = qBound(0, r5, 31);
            g5 = qBound(0, g5, 31);
            b5 = qBound(0, b5, 31);
            
            // SNES 15bit BGR フォーマット: ?bbbbbgg gggrrrrr (リトルエンディアン)
            // ビット配置: bit14-10=Blue, bit9-5=Green, bit4-0=Red, bit15=未使用
            quint16 snesColor = (b5 << 10) | (g5 << 5) | r5;
            
            // デバッグ情報（最初のパレットのみ）
            if (paletteIdx == 0) {
                qDebug() << QString("Color %1: RGB(%2,%3,%4) -> BGR15(%5,%6,%7) = 0x%8")
                    .arg(colorIdx).arg(r8).arg(g8).arg(b8).arg(r5).arg(g5).arg(b5)
                    .arg(snesColor, 4, 16, QChar('0'));
            }
            
            // リトルエンディアンで書き込み（下位バイト、上位バイト）
            stream << snesColor;
        }
    }
    
    qint64 bytesWritten = file.size();
    qDebug() << "SNES palette saved - Total bytes written:" << bytesWritten;
    
    file.close();
    return true;
}

bool ColorFileManager::loadSNESPalette(const QString& filePath, std::vector<std::vector<QColor>>& palettes) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "Failed to open file for reading:" << filePath;
        return false;
    }
    
    QDataStream stream(&file);
    stream.setByteOrder(QDataStream::LittleEndian);
    
    qint64 fileSize = file.size();
    int expectedColors = 16 * 16; // 16 palettes × 16 colors
    int expectedFileSize = expectedColors * 2; // 2 bytes per color
    
    qDebug() << "Loading SNES 15bit BGR palette - File size:" << fileSize << "bytes, Expected:" << expectedFileSize;
    
    if (fileSize < expectedFileSize) {
        qDebug() << "File too small - expected at least" << expectedFileSize << "bytes, got" << fileSize;
        return false;
    }
    
    // パレット配列を初期化
    palettes.clear();
    palettes.resize(16);
    for (auto& palette : palettes) {
        palette.resize(16);
    }
    
    // 各パレットの16色を読み込み
    for (int paletteIdx = 0; paletteIdx < 16; ++paletteIdx) {
        for (int colorIdx = 0; colorIdx < 16; ++colorIdx) {
            quint16 snesColor;
            stream >> snesColor;
            
            // SNES 15bit BGR フォーマット: ?bbbbbgg gggrrrrr から RGB に変換
            int r5 = snesColor & 0x1F;        // bit 4-0: Red
            int g5 = (snesColor >> 5) & 0x1F; // bit 9-5: Green  
            int b5 = (snesColor >> 10) & 0x1F;// bit 14-10: Blue
            
            // 5bit -> 8bit 変換 (0-31 -> 0-255)
            int r8 = (r5 * 255 + 15) / 31; // 四捨五入
            int g8 = (g5 * 255 + 15) / 31;
            int b8 = (b5 * 255 + 15) / 31;
            
            // 範囲チェック
            r8 = qBound(0, r8, 255);
            g8 = qBound(0, g8, 255);
            b8 = qBound(0, b8, 255);
            
            palettes[paletteIdx][colorIdx] = QColor(r8, g8, b8);
            
            // デバッグ情報（最初のパレットのみ）
            if (paletteIdx == 0) {
                qDebug() << QString("Color %1: BGR15(0x%2) -> RGB(%3,%4,%5)")
                    .arg(colorIdx).arg(snesColor, 4, 16, QChar('0'))
                    .arg(r8).arg(g8).arg(b8);
            }
        }
    }
    
    qDebug() << "SNES palette loaded - Total colors loaded:" << (16 * 16);
    
    file.close();
    return true;
}