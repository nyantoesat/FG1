#include "Cage.h"
#include <Novice.h>

namespace {

// 画像のサイズ（Resources フォルダの画像と合わせる）
const int kSideWidth = 48;  // cage_left.png / cage_right.png の横幅
const int kMidWidth = 16;   // cage_mid.png の横幅（くり返して並べる）
const int kChainHeight = 16; // chain.png の縦幅

// 画像は最初に使うときに1回だけ読み込む（Novice::Initialize の後なので安全）
struct CageTextures {
	int left = Novice::LoadTexture("./image/cage_left.png");
	int mid = Novice::LoadTexture("./image/cage_mid.png");
	int right = Novice::LoadTexture("./image/cage_right.png");
	int breakFloor = Novice::LoadTexture("./image/break_floor.png");
	int breakCrack = Novice::LoadTexture("./image/break_floor_crack.png");
	int chain = Novice::LoadTexture("./image/chain.png");
};
//
const CageTextures& Tex() {
	static CageTextures textures;
	return textures;
}

} // namespace

// 崩れる床の上にいるか
bool Cage::IsOnBreakFloor(float left, float right) const {
	Rect r = GetBreakRect();
	float center = (left + right) * 0.5f;

	return center >= r.x && center < r.x + r.w;
}

// 着地可能か
bool Cage::CanLand(float left, float right) const {
	if (right <= x || left >= x + width) {
		return false;
	}

	if (breakEnabled && floorState == FloorState::Broken && IsOnBreakFloor(left, right)) {
		return false;
	}

	return true;
}

// 崩れる床の更新
void Cage::UpdateFloor(bool playerStanding) {
	if (!breakEnabled) {
		return;
	}

	switch (floorState) {
	case FloorState::Normal:
		if (playerStanding) {
			floorState = FloorState::Cracking;
			floorTimer = kBreakFrames;
		}
		break;

	case FloorState::Cracking:
		floorTimer--;

		if (floorTimer <= 0) {
			floorState = FloorState::Broken;
			floorTimer = kRestoreFrames;
		}
		break;

	case FloorState::Broken:
		floorTimer--;

		if (floorTimer <= 0) {
			floorState = FloorState::Normal;
			floorTimer = 0;
		}
		break;
	}
}

void Cage::ResetFloor() {
	floorState = FloorState::Normal;
	floorTimer = 0;
}

void Cage::Draw() const {
	const CageTextures& t = Tex();
	const int ix = (int)x;
	const int iy = (int)y;
	const int iw = (int)width;

	// ---- ワイヤー（鎖）: 画面の上から足場の上まで並べる ----
	const int chainX = ix + iw / 2 - 4;
	for (int cy = iy - kChainHeight; cy > -kChainHeight; cy -= kChainHeight) {
		Novice::DrawSprite(chainX, cy, t.chain, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
	}

	// ---- 足場本体（3分割: 左端・真ん中・右端）----
	// FLOOR UP で幅が変わっても、端の飾りは伸びずに真ん中だけ増える
	Novice::DrawSprite(ix, iy, t.left, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
	Novice::DrawSprite(ix + iw - kSideWidth, iy, t.right, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);

	const int midWidth = iw - kSideWidth * 2;
	if (midWidth > 0) {
		// 真ん中のパーツを何枚並べるか（ぴったり割り切れないときは少しだけ伸ばす）
		int count = (midWidth + kMidWidth / 2) / kMidWidth;
		if (count < 1) {
			count = 1;
		}
		const float pieceWidth = (float)midWidth / count;
		const float scaleX = pieceWidth / kMidWidth;

		for (int i = 0; i < count; i++) {
			int px = ix + kSideWidth + (int)(i * pieceWidth);
			Novice::DrawSprite(px, iy, t.mid, scaleX, 1.0f, 0.0f, 0xFFFFFFFF);
		}
	}

	// ---- 崩れる床 ----
	if (breakEnabled) {
		Rect r = GetBreakRect();

		if (floorState == FloorState::Broken) {
			// 崩れた部分は背景色でかくす（穴が開いたように見える）
			Novice::DrawBox((int)r.x, (int)r.y, (int)r.w, 12, 0.0f, 0x1C2033FF, kFillModeSolid);
		} else {
			int tex = floorState == FloorState::Cracking ? t.breakCrack : t.breakFloor;

			// ひび割れ中は少し揺らす
			int shake = (floorState == FloorState::Cracking && (floorTimer / 3) % 2 == 0) ? 1 : 0;

			Novice::DrawSprite((int)r.x + shake, (int)r.y, tex, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
		}
	}
}
