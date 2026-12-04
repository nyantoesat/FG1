#pragma once

class TitleScene {
public:
	void Initialize();
	void Update();
	void Draw();

	bool IsFinished() const;

	int GetSelectedRounds() const;
	int GetSelectedLives() const;  // HP（ハート数）
	int GetSelectedStocks() const; // 残機（ライフ数）

private:
	// 選択項目
	enum Item { kItemRounds, kItemHp, kItemStocks, kItemCount };

	int selectedRounds_ = 5;
	int selectedLives_ = 3;  // HP
	int selectedStocks_ = 9; // 残機（猫の9つの命）
	int selectedItem_ = 0;

	int timer_ = 0;
	bool finished_ = false;

	static constexpr int kMinRounds = 1;
	static constexpr int kMaxRounds = 10;

	static constexpr int kMinLives = 3; // HPは最低3
	static constexpr int kMaxLives = 10;

	static constexpr int kMinStocks = 1;
	static constexpr int kMaxStocks = 9;
};
