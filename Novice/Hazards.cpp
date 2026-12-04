#include "Hazards.h"
#include "Cage.h"
#include "Config.h"
#include <Novice.h>
#include <cmath>

namespace {

// ===================== Rock画像 =====================

int GetRockTexture() {
	static int texture = Novice::LoadTexture("./image/rock.png");

	return texture;
}

int GetRockWarningTexture() {
	static int texture = Novice::LoadTexture("./image/rock.png");

	return texture;
}

// 警告時に見せる岩の高さ
constexpr float kWarningVisibleHeight = 10.0f;

// ===================== Arrow画像 =====================

int GetLeftArrowTexture() {
	static int texture = Novice::LoadTexture("./image/ice_arrow_left.png");

	return texture;
}

int GetRightArrowTexture() {
	static int texture = Novice::LoadTexture("./image/ice_arrow_right.png");

	return texture;
}

// 左向きの警告用画像
int GetLeftArrowWarningTexture() {
	static int texture = Novice::LoadTexture("./image/ice_arrow_left.png");

	return texture;
}

// 右向きの警告用画像
int GetRightArrowWarningTexture() {
	static int texture = Novice::LoadTexture("./image/ice_arrow_right.png");

	return texture;
}

// 警告時に見せる矢の長さ
constexpr int kArrowWarningVisibleWidth = 10;

// 矢の元画像サイズ
constexpr int kArrowTextureWidth = 40;
constexpr int kArrowTextureHeight = 8;

// ===================== Bat画像 =====================

const int* GetBatTextures() {
	static const int textures[3] = {Novice::LoadTexture("./image/bat1.png"), Novice::LoadTexture("./image/bat2.png"), Novice::LoadTexture("./image/bat3.png")};

	return textures;
}

// 羽ばたきアニメーションの順番
constexpr int kBatAnimationOrder[4] = {0, 1, 2, 1};

// トゲの位置（足場の左端から）
// ※ プレイヤーの出現位置（足場の中央）と重ならないように 20
constexpr float kSpikeOffsetX = 20.0f;

} // namespace

// ===================== Rock =====================

void Rock::Update(const Cage& cage, float speedScale) {
	if (warnTimer > 0) {
		warnTimer--;
		return;
	}

	vy += 0.4f * speedScale;

	float maxSpeed = 10.0f * speedScale;

	if (vy > maxSpeed) {
		vy = maxSpeed;
	}

	y += vy;

	Rect c = cage.GetRect();

	if (x + kSize > c.x && x < c.x + c.w && y + kSize >= c.y && y < c.y + 20.0f) {

		alive = false;
	}

	if (y > kWindowHeight) {
		alive = false;
	}
}

void Rock::Draw() const {
	// 落下前の警告表示
	if (warnTimer > 0) {

		// 赤い警告ライン
		if ((warnTimer / 6) % 2 == 0) {
			Novice::DrawBox((int)x, 0, (int)kSize, kWindowHeight, 0.0f, 0xF0505030, kFillModeSolid);
		}

		const int warningTexture = GetRockWarningTexture();

		// 岩の下部分だけ表示
		const int warningX = (int)(x - kOffsetX);

		const int warningY = (int)(-kSize - kOffsetY + kWarningVisibleHeight);

		Novice::DrawSprite(warningX, warningY, warningTexture, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);

		return;
	}

	// 落石本体
	const int texture = GetRockTexture();

	const int drawX = (int)(x - kOffsetX);
	const int drawY = (int)(y - kOffsetY);

	Novice::DrawSprite(drawX, drawY, texture, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
}

// ===================== Arrow =====================

void Arrow::Update(float speedScale) {
	if (warnTimer > 0) {
		warnTimer--;
		return;
	}

	// 矢の移動
	x += dir * kSpeed * speedScale;

	// 移動範囲外に出たら消去
	if (x > kShaftRight || x + kLength < kShaftLeft) {

		alive = false;
	}
}

void Arrow::Draw() const {

	// ===================== 発射前の警告 =====================

	if (warnTimer > 0) {

		// 警告画像を点滅させる
		if ((warnTimer / 5) % 2 == 0) {

			// 左側から右方向へ発射
			if (dir > 0) {

				const int texture = GetRightArrowWarningTexture();

				// 右向きの矢の先端だけ描画
				Novice::DrawSpriteRect(
				    (int)kShaftLeft, (int)y, kArrowTextureWidth - kArrowWarningVisibleWidth, 0, kArrowWarningVisibleWidth, kArrowTextureHeight, texture, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
			}

			// 右側から左方向へ発射
			else {

				const int texture = GetLeftArrowWarningTexture();

				// 左向きの矢の先端だけ描画
				Novice::DrawSpriteRect((int)kShaftRight - kArrowWarningVisibleWidth, (int)y, 0, 0, kArrowWarningVisibleWidth, kArrowTextureHeight, texture, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
			}
		}

		return;
	}

	// ===================== 発射後の矢 =====================

	const int texture = dir > 0 ? GetRightArrowTexture() : GetLeftArrowTexture();

	Novice::DrawSprite((int)x, (int)y, texture, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
}

// ===================== Bat =====================

void Bat::Update(const Vector2& target, float speedScale) {
	float dx = target.x - (pos.x + kWidth * 0.5f);

	float dy = target.y - (pos.y + kHeight * 0.5f);

	float len = std::sqrt(dx * dx + dy * dy);

	float actualSpeed = speed * speedScale;

	// プレイヤーを追尾
	if (len > 1.0f) {
		vel.x += (dx / len * actualSpeed - vel.x) * 0.04f;

		vel.y += (dy / len * actualSpeed - vel.y) * 0.04f;
	}

	// 上下に揺れながら移動
	phase += 0.15f * speedScale;

	pos.x += vel.x;

	pos.y += vel.y + std::sin(phase) * 1.2f * speedScale;

	// 移動範囲を制限
	pos.x = Clamp(pos.x, kShaftLeft, kShaftRight - kWidth);

	// 羽ばたきアニメーション
	animationTimer++;

	if (animationTimer >= kAnimationSpeed) {
		animationTimer = 0;

		animationFrame++;

		if (animationFrame >= kAnimationFrameCount) {
			animationFrame = 0;
		}
	}
}

void Bat::Draw() const {

	const int* textures = GetBatTextures();

	const int textureIndex = kBatAnimationOrder[animationFrame];

	const int texture = textures[textureIndex];

	// 当たり判定の中心座標
	const float centerX = pos.x + kWidth * 0.5f;

	const float centerY = pos.y + kHeight * 0.5f;

	// 画像の中心と当たり判定を合わせる
	const int drawX = (int)(centerX - kTextureSize * 0.5f);

	const int drawY = (int)(centerY - kTextureSize * 0.5f);

	Novice::DrawSprite(drawX, drawY, texture, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
}

// ===================== Spike =====================

void Spike::Initialize(const Cage& cage) {
	x = cage.x + kSpikeOffsetX;
	y = cage.y;

	state = State::Warning;
	timer = kWarnFrames;
}

void Spike::Update(const Cage& cage) {
	x = cage.x + kSpikeOffsetX;
	y = cage.y;

	timer--;

	if (timer > 0) {
		return;
	}

	switch (state) {
	case State::Warning:
		state = State::Active;
		timer = kActiveFrames;
		break;

	case State::Active:
		state = State::Rest;
		timer = kRestFrames;
		break;

	case State::Rest:
		state = State::Warning;
		timer = kWarnFrames;
		break;
	}
}

void Spike::Draw() const {
	if (state == State::Rest) {
		return;
	}

	// トゲの警告表示
	if (state == State::Warning) {
		if ((timer / 6) % 2 == 0) {
			Novice::DrawBox((int)x, (int)y - 5, (int)kWidth, 5, 0.0f, 0xF05050FF, kFillModeSolid);
		}

		return;
	}

	const int spikeCount = 5;
	const float spikeWidth = kWidth / spikeCount;

	for (int i = 0; i < spikeCount; i++) {
		float sx = x + i * spikeWidth;

		Novice::DrawTriangle((int)sx, (int)y, (int)(sx + spikeWidth * 0.5f), (int)(y - kHeight), (int)(sx + spikeWidth), (int)y, 0xF05050FF, kFillModeSolid);
	}
}
