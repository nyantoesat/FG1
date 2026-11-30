#include "Player.h"
#include "Cage.h"
#include "Input.h"
#include "Map.h"

#include <Novice.h>
#include <cmath>

namespace {

int ToTile(float pixel) { return (int)std::floor(pixel / kTileSize); }

// プレイヤー画像の元サイズ
constexpr int kTextureSize = 64;

// プレイヤーの描画倍率
constexpr float kPlayerDrawScale = 1.0f;

// 画像と透明な余白の情報
struct PlayerSprite {
	int texture;
	int left;
	int right;
	int bottom;
};

// ===================== 待機画像 =====================

const PlayerSprite* GetIdleSprites() {
	static const PlayerSprite sprites[3] = {
	    {Novice::LoadTexture("./image/Player1.png"), 16, 60, 62},
        {Novice::LoadTexture("./image/Player2.png"), 16, 60, 62},
        {Novice::LoadTexture("./image/Player3.png"), 16, 60, 62}
    };

	return sprites;
}

// ===================== 左移動画像 =====================

const PlayerSprite* GetLeftRunSprites() {
	static const PlayerSprite sprites[3] = {
	    {Novice::LoadTexture("./image/Player_leftrun1.png"), 12, 56, 60},
	    {Novice::LoadTexture("./image/Player_leftrun2.png"), 12, 56, 58},
	    {Novice::LoadTexture("./image/Player_leftrun3.png"), 12, 56, 58}
    };

	return sprites;
}

// ===================== 右移動画像 =====================

const PlayerSprite* GetRightRunSprites() {
	static const PlayerSprite sprites[3] = {
	    {Novice::LoadTexture("./image/Player_rightrun1.png"), 8, 52, 60},
	    {Novice::LoadTexture("./image/Player_rightrun2.png"), 8, 52, 58},
	    {Novice::LoadTexture("./image/Player_rightrun3.png"), 8, 52, 58}
    };

	return sprites;
}

} // namespace

// ===================== 初期位置 =====================

void Player::Spawn(float x, float y) {
	pos_ = {x, y};
	vel_ = {0.0f, 0.0f};

	prevBottom_ = y + kPlayerHeight;
	onGround_ = false;

	coyoteTimer_ = 0;
	jumpBufferTimer_ = 0;

	wallSide_ = 0;
	wallJumpLock_ = 0;

	// 初期の向き
	facing_ = -1;

	// アニメーション初期化
	animationState_ = AnimationState::Idle;
	animationFrame_ = 0;
	animationTimer_ = 0;

	// プレイヤー画像を読み込む
	GetIdleSprites();
	GetLeftRunSprites();
	GetRightRunSprites();
}

// ===================== 更新 =====================

void Player::Update(const Map& map, const Cage& cage, bool controllable) {
	prevBottom_ = pos_.y + kPlayerHeight;

	// 足場に乗っていたら一緒に動く
	if (onGround_) {
		pos_.y += cage.vy;
		prevBottom_ += cage.vy;
	}

	HandleHorizontal(controllable);
	UpdateWallHang(map, controllable);
	HandleJump(controllable);
	ApplyGravity(controllable);

	MoveX(map);
	MoveY(map, cage);

	if (invincibleTimer_ > 0) {
		invincibleTimer_--;
	}

	if (wallJumpLock_ > 0) {
		wallJumpLock_--;
	}

	// アニメーション更新
	UpdateAnimation();
}

// ===================== アニメーション更新 =====================

void Player::UpdateAnimation() {

	AnimationState nextState;

	// 空中
	if (!onGround_) {
		nextState = AnimationState::Jump;
	}

	// 移動中
	else if (std::fabs(vel_.x) > 0.1f) {
		nextState = AnimationState::Run;
	}

	// 待機中
	else {
		nextState = AnimationState::Idle;
	}

	// 状態が変化したらアニメーションを初期化
	if (animationState_ != nextState) {
		animationState_ = nextState;
		animationFrame_ = 0;
		animationTimer_ = 0;
	}

	// ジャンプ中は走行画像の1枚目を使用
	if (animationState_ == AnimationState::Jump) {
		animationFrame_ = 0;
		return;
	}

	int animationSpeed = animationState_ == AnimationState::Run ? kRunAnimationSpeed : kIdleAnimationSpeed;

	animationTimer_++;

	if (animationTimer_ >= animationSpeed) {
		animationTimer_ = 0;

		animationFrame_++;

		if (animationFrame_ >= kAnimationFrameCount) {
			animationFrame_ = 0;
		}
	}
}

// ===================== 横移動 =====================

void Player::HandleHorizontal(bool controllable) {
	int dir = 0;

	// 壁ジャンプ直後は左右入力を受け付けない
	if (controllable && wallJumpLock_ == 0) {
		if (Input::Left()) {
			dir--;
		}

		if (Input::Right()) {
			dir++;
		}
	}

	if (dir != 0) {
		float accel = onGround_ ? kPlayerGroundAccel : kPlayerAirAccel;

		float maxSpeed = kPlayerMaxSpeed * speedMultiplier_;

		vel_.x = Clamp(vel_.x + dir * accel * speedMultiplier_, -maxSpeed, maxSpeed);

		// 入力方向に向きを変更
		facing_ = dir;
	} else if (wallJumpLock_ == 0) {
		vel_.x *= onGround_ ? kPlayerGroundFriction : kPlayerAirFriction;

		if (std::fabs(vel_.x) < 0.1f) {
			vel_.x = 0.0f;
		}
	}
}

// ===================== 壁つかまり =====================

void Player::UpdateWallHang(const Map& map, bool controllable) {
	const int prevSide = wallSide_;
	wallSide_ = 0;

	if (!controllable || onGround_ || wallJumpLock_ > 0) {
		return;
	}

	float top = pos_.y + 4.0f;
	float bottom = pos_.y + kPlayerHeight - 4.0f;

	bool touchLeft = map.IsSolidAtPixel(pos_.x - 1.0f, top) || map.IsSolidAtPixel(pos_.x - 1.0f, bottom);

	bool touchRight = map.IsSolidAtPixel(pos_.x + kPlayerWidth + 1.0f, top) || map.IsSolidAtPixel(pos_.x + kPlayerWidth + 1.0f, bottom);

	bool climbKey = Input::Up() || Input::Down();

	if (touchRight && (Input::Right() || climbKey)) {

		wallSide_ = 1;
	} else if (touchLeft && (Input::Left() || climbKey)) {

		wallSide_ = -1;
	} else if (prevSide == 1 && touchRight && !Input::Left()) {

		wallSide_ = 1;
	} else if (prevSide == -1 && touchLeft && !Input::Right()) {

		wallSide_ = -1;
	}

	if (wallSide_ != 0) {
		facing_ = wallSide_;
	}
}

// ===================== ジャンプ =====================

void Player::HandleJump(bool controllable) {
	if (controllable && Input::JumpTrigger()) {
		jumpBufferTimer_ = kJumpBufferFrames;
	} else if (jumpBufferTimer_ > 0) {
		jumpBufferTimer_--;
	}

	if (onGround_) {
		coyoteTimer_ = kCoyoteFrames;
	} else if (coyoteTimer_ > 0) {
		coyoteTimer_--;
	}

	if (jumpBufferTimer_ == 0) {
		return;
	}

	if (coyoteTimer_ > 0) {
		// 通常ジャンプ
		vel_.y = -kJumpPower * jumpMultiplier_;
	} else if (wallSide_ != 0) {
		// 壁ジャンプ
		vel_.x = -wallSide_ * kWallJumpX * speedMultiplier_;

		vel_.y = -kWallJumpY * jumpMultiplier_;

		facing_ = -wallSide_;

		wallJumpLock_ = kWallJumpLockFrames;
		wallSide_ = 0;
	} else {
		return;
	}

	jumpBufferTimer_ = 0;
	coyoteTimer_ = 0;
	onGround_ = false;
}

// ===================== 重力 =====================

void Player::ApplyGravity(bool controllable) {
	if (wallSide_ != 0) {
		if (Input::Up()) {
			vel_.y = -kClimbUpSpeed * speedMultiplier_;
		} else if (Input::Down()) {
			vel_.y = kClimbDownSpeed;
		} else {
			vel_.y = kWallSlideSpeed;
		}

		vel_.x = 0.0f;
		return;
	}

	float gravity = kGravity;

	if (vel_.y < 0.0f && !(controllable && Input::JumpPress())) {

		gravity *= 2.2f;
	}

	vel_.y += gravity;

	if (vel_.y > kMaxFallSpeed) {
		vel_.y = kMaxFallSpeed;
	}
}

// ===================== 横方向の当たり判定 =====================

void Player::MoveX(const Map& map) {
	pos_.x += vel_.x;

	int top = ToTile(pos_.y);

	int bottom = ToTile(pos_.y + kPlayerHeight - 0.01f);

	if (vel_.x > 0.0f) {
		int tx = ToTile(pos_.x + kPlayerWidth - 0.01f);

		for (int ty = top; ty <= bottom; ty++) {
			if (map.IsSolid(tx, ty)) {
				pos_.x = tx * (float)kTileSize - kPlayerWidth;

				vel_.x = 0.0f;
				break;
			}
		}
	} else if (vel_.x < 0.0f) {
		int tx = ToTile(pos_.x);

		for (int ty = top; ty <= bottom; ty++) {
			if (map.IsSolid(tx, ty)) {
				pos_.x = (tx + 1) * (float)kTileSize;

				vel_.x = 0.0f;
				break;
			}
		}
	}
}

// ===================== 縦方向の当たり判定 =====================

void Player::MoveY(const Map& map, const Cage& cage) {
	(void)map;

	pos_.y += vel_.y;
	onGround_ = false;

	Rect c = cage.GetRect();

	float left = pos_.x;
	float right = pos_.x + kPlayerWidth;
	float bottom = pos_.y + kPlayerHeight;

	bool overlapX = right > c.x && left < c.x + c.w;

	bool canLand = cage.CanLand(left, right);

	if (overlapX && canLand && vel_.y >= 0.0f && prevBottom_ <= c.y + 1.0f && bottom >= c.y) {

		pos_.y = c.y - kPlayerHeight;

		vel_.y = 0.0f;
		onGround_ = true;
		wallSide_ = 0;
	}

	if (pos_.y < 0.0f) {
		pos_.y = 0.0f;

		if (vel_.y < 0.0f) {
			vel_.y = 0.0f;
		}
	}
}

// ===================== ダメージ =====================

bool Player::Damage() {
	if (invincibleTimer_ > 0 || hearts_ <= 0) {
		return false;
	}

	hearts_--;
	invincibleTimer_ = kInvincibleFrames;

	return true;
}

// ===================== 落下ダメージ =====================

void Player::LoseHeart() {
	if (hearts_ > 0) {
		hearts_--;
	}

	invincibleTimer_ = kInvincibleFrames;
}

// ===================== 踏みつけ =====================

void Player::Bounce() {
	vel_.y = -10.0f;
	onGround_ = false;
	wallSide_ = 0;
}

// ===================== 描画 =====================

void Player::Draw() const {

	// ダメージ時の点滅
	if (invincibleTimer_ > 0 && (invincibleTimer_ / 4) % 2 == 0) {
		return;
	}

	const PlayerSprite* sprite = nullptr;

	bool flipX = false;

	// 待機中
	if (animationState_ == AnimationState::Idle) {

		sprite = &GetIdleSprites()[animationFrame_];

		// 待機画像は左向きなので
		// 右向きの場合だけ左右反転する
		flipX = facing_ > 0;
	}

	// 左移動・左向きジャンプ
	else if (facing_ < 0) {

		sprite = &GetLeftRunSprites()[animationFrame_];
	}

	// 右移動・右向きジャンプ
	else {

		sprite = &GetRightRunSprites()[animationFrame_];
	}

	// 当たり判定の横方向の中心
	float centerX = pos_.x + kPlayerWidth * 0.5f;

	// 当たり判定の足元
	float bottomY = pos_.y + kPlayerHeight;

	// 画像内のキャラクターの中心
	float spriteCenterX = (sprite->left + sprite->right) * 0.5f;

	// 透明な余白を考慮した描画位置
	float drawX = centerX - spriteCenterX * kPlayerDrawScale;

	float drawY = bottomY - sprite->bottom * kPlayerDrawScale;

	float scaleX = kPlayerDrawScale;

	// 右向き待機画像の反転
	if (flipX) {
		scaleX = -kPlayerDrawScale;

		drawX = centerX + spriteCenterX * kPlayerDrawScale;
	}

	// プレイヤー画像を描画
	Novice::DrawSprite((int)drawX, (int)drawY, sprite->texture, scaleX, kPlayerDrawScale, 0.0f, 0xFFFFFFFF);
}