#pragma once

#include "Config.h"
#include "MathUtil.h"

class Map;
struct Cage;

class Player {
public:
	void Spawn(float x, float y);
	void Update(const Map& map, const Cage& cage, bool controllable);
	void Draw() const;

	bool Damage();
	void LoseHeart();
	void Bounce();

	void SetMaxHearts(int hearts) {
		maxHearts_ = hearts;
		hearts_ = maxHearts_;
		invincibleTimer_ = 0;
	}

	void RefillHearts() {
		hearts_ = maxHearts_;
		invincibleTimer_ = 0;
	}

	void SetMovementMultiplier(float speed, float jump) {
		speedMultiplier_ = speed;
		jumpMultiplier_ = jump;
	}

	// シールドがダメージを防いだ際に使用
	void RestoreOneHeart() {
		if (hearts_ < maxHearts_) {
			hearts_++;
		}
	}

	int GetHearts() const { return hearts_; }

	int GetMaxHearts() const { return maxHearts_; }

	Rect GetRect() const { return {pos_.x, pos_.y, kPlayerWidth, kPlayerHeight}; }

	Vector2 GetCenter() const { return {pos_.x + kPlayerWidth * 0.5f, pos_.y + kPlayerHeight * 0.5f}; }

	const Vector2& GetVelocity() const { return vel_; }

	float GetPrevBottom() const { return prevBottom_; }

	bool IsOnGround() const { return onGround_; }

	bool IsOnWall() const { return wallSide_ != 0; }

	bool FellOut() const { return pos_.y > kWindowHeight + 40.0f; }

private:
	void HandleHorizontal(bool controllable);
	void UpdateWallHang(const Map& map, bool controllable);
	void HandleJump(bool controllable);
	void ApplyGravity(bool controllable);
	void MoveX(const Map& map);
	void MoveY(const Map& map, const Cage& cage);

	// アニメーション更新
	void UpdateAnimation();

	enum class AnimationState { Idle, Run, Jump };

	// アニメーション設定
	static constexpr int kAnimationFrameCount = 3;
	static constexpr int kIdleAnimationSpeed = 12;
	static constexpr int kRunAnimationSpeed = 6;

	AnimationState animationState_ = AnimationState::Idle;

	int animationFrame_ = 0;
	int animationTimer_ = 0;

	Vector2 pos_ = {0.0f, 0.0f};
	Vector2 vel_ = {0.0f, 0.0f};

	float prevBottom_ = 0.0f;

	// -1 = 左向き、1 = 右向き
	int facing_ = -1;

	bool onGround_ = false;

	int coyoteTimer_ = 0;
	int jumpBufferTimer_ = 0;

	// 壁つかまり
	int wallSide_ = 0;
	int wallJumpLock_ = 0;

	int maxHearts_ = kMaxHearts;
	int hearts_ = kMaxHearts;
	int invincibleTimer_ = 0;

	float speedMultiplier_ = 1.0f;
	float jumpMultiplier_ = 1.0f;
};