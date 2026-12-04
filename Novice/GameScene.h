#pragma once

#include "Cage.h"
#include "Hazards.h"
#include "Map.h"
#include "Player.h"
#include "SkillManager.h"

#include <vector>

class GameScene {
public:
	// totalLives = HP（ハート数）, totalStocks = 残機
	void Initialize(int totalRounds, int totalLives, int totalStocks);
	void Update();
	void Draw();

	void ResumeAfterSkill(const SkillManager& skills);

	bool IsCleared() const;
	bool IsGameOver() const;
	bool NeedsSkillSelection() const;

	int GetTotalRounds() const;
	int GetReachedRound() const;
	int GetStocks() const { return stocks_; }

private:
	enum class State { Play, Descend, Arrive, SkillPending, SkillReady, LifeLost, GameOver };

	void StartCircle();
	void UpdatePlay();
	void UpdateWaves();
	void SpawnHazards();
	void CheckHits();

	void PutPlayerOnCage();
	void ClearHazards();

	void SpawnRock();
	void SpawnArrow();
	void SpawnBat();

	void DrawHud() const;
	void ApplySkills(const SkillManager& skills);

	bool TakeDamage();
	void HandleDamageResult();

	Map map_;
	Cage cage_;
	Player player_;

	std::vector<Rock> rocks_;
	std::vector<Arrow> arrows_;
	std::vector<Bat> bats_;

	Spike spike_;

	State state_ = State::Play;

	int stateTimer_ = 0;
	int totalRounds_ = 5;
	int circle_ = 0;
	int wave_ = 0;
	int batsKilled_ = 0;

	// 残機
	int stocks_ = 9;

	int waveTimer_ = 0;
	int breakTimer_ = 0;
	int rockTimer_ = 0;
	int arrowTimer_ = 0;
	int batTimer_ = 0;

	int shieldCharges_ = 0;
	int appliedHealLevel_ = 0;

	float enemySpeedScale_ = 1.0f;

	bool cleared_ = false;
	bool damageTakenThisFrame_ = false;

	// 60FPS × 1秒
	static constexpr int kSkillReadyFrames = 60;

	// 残機が減ったときの演出時間（1.5秒）
	static constexpr int kLifeLostFrames = 90;
};
