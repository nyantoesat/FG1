#include "Map.h"
#include "Config.h"
#include <Novice.h>
#include <cmath>

// ===================== 初期化 =====================

void Map::Initialize() {
	rows_.clear();

	// 左右に壁 (kWallTiles 枚)、真ん中は空白のシャフト
	for (int y = 0; y < kMapRows; y++) {
		std::string row(kWallTiles, '#');
		row += std::string(kMapCols - kWallTiles * 2, '.');
		row += std::string(kWallTiles, '#');
		rows_.push_back(row);
	}
}

// ===================== 当たり判定 =====================

bool Map::IsSolid(int tx, int ty) const {
	// 画面の左右の外側は壁
	if (tx < 0 || tx >= Cols()) {
		return true;
	}

	// 画面の上下の外側も、壁は同じように続いている扱い
	if (ty < 0) {
		ty = 0;
	}
	if (ty >= Rows()) {
		ty = Rows() - 1;
	}

	// '#' のタイルだけ当たり判定あり
	return rows_[ty][tx] == '#';
}

// ===================== ピクセル座標での判定 =====================

bool Map::IsSolidAtPixel(float px, float py) const { return IsSolid((int)std::floor(px / kTileSize), (int)std::floor(py / kTileSize)); }

// ===================== 描画 =====================

void Map::Draw() const {
	// 仮の絵（あとで壁のスプライトに差し替える）
	for (int ty = 0; ty < Rows(); ty++) {
		for (int tx = 0; tx < Cols(); tx++) {
			if (rows_[ty][tx] == '#') {
				Novice::DrawBox(tx * kTileSize, ty * kTileSize, kTileSize, kTileSize, 0.0f, 0x23465AFF, kFillModeSolid);
			}
		}
	}
}