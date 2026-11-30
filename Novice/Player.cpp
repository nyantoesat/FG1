#include "Player.h"
#include "Cage.h"
#include "Input.h"
#include "Map.h"
#include <Novice.h>
#include <cmath>

namespace {

int ToTile(float pixel) { return (int)std::floor(pixel / kTileSize); }

} // namespace

// 初期位置
void Player::Spawn(float x, float y) {
	pos_ = {x, y};
	vel_ = {0.0f, 0.0f};

	prevBottom_ = y + kPlayerHeight;
	onGround_ = false;

	coyoteTimer_ = 0;
	jumpBufferTimer_ = 0;

	wallSide_ = 0;
	wallJumpLock_ = 0;
}

// 更新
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
}

// 横移動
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

		facing_ = dir;
	} else if (wallJumpLock_ == 0) {
		vel_.x *= onGround_ ? kPlayerGroundFriction : kPlayerAirFriction;

		if (std::fabs(vel_.x) < 0.1f) {
			vel_.x = 0.0f;
		}
	}
}

// 壁つかまり
// 空中で壁に触れていて、壁の方向キー or 上下キーを押しているとつかまる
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
		wallSide_ = 1; // 一度つかまったら、反対キーを押すまで離さない
	} else if (prevSide == -1 && touchLeft && !Input::Right()) {
		wallSide_ = -1;
	}

	if (wallSide_ != 0) {
		facing_ = wallSide_;
	}
}

// ジャンプ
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
		// 壁ジャンプ: 壁と反対方向に飛ぶ
		vel_.x = -wallSide_ * kWallJumpX * speedMultiplier_;
		vel_.y = -kWallJumpY * jumpMultiplier_;
		facing_ = -wallSide_;
		wallJumpLock_ = kWallJumpLockFrames;
		wallSide_ = 0;
	} else {
		return; // 今はジャンプできない（入力は少しの間覚えておく）
	}

	jumpBufferTimer_ = 0;
	coyoteTimer_ = 0;
	onGround_ = false;
}

// 重力
void Player::ApplyGravity(bool controllable) {
	if (wallSide_ != 0) {
		// 壁につかまっている間は重力なし
		// W: 登る / S: 降りる / 何もしない: ゆっくりずり落ちる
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

// 横方向の当たり判定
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

// 縦方向の当たり判定
void Player::MoveY(const Map& map, const Cage& cage) {
	(void)map; // 壁は縦なので、Y方向は足場だけ判定する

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

// ダメージ
bool Player::Damage() {
	if (invincibleTimer_ > 0 || hearts_ <= 0) {
		return false;
	}

	hearts_--;
	invincibleTimer_ = kInvincibleFrames;

	return true;
}

// 落下ダメージ
void Player::LoseHeart() {
	if (hearts_ > 0) {
		hearts_--;
	}

	invincibleTimer_ = kInvincibleFrames;
}

// 踏みつけ
void Player::Bounce() {
	vel_.y = -10.0f;
	onGround_ = false;
	wallSide_ = 0;
}

// 描画
void Player::Draw() const {
	if (invincibleTimer_ > 0 && (invincibleTimer_ / 4) % 2 == 0) {
		return;
	}

	Novice::DrawBox((int)pos_.x, (int)pos_.y, (int)kPlayerWidth, (int)kPlayerHeight, 0.0f, 0xE8F8F0FF, kFillModeSolid);

	int eyeX = facing_ > 0 ? (int)(pos_.x + kPlayerWidth) - 8 : (int)pos_.x + 4;

	Novice::DrawBox(eyeX, (int)pos_.y + 8, 4, 6, 0.0f, 0x1C2033FF, kFillModeSolid);
}