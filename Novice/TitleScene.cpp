#include "TitleScene.h"
#include "Input.h"

#include <Novice.h>

namespace {

// 値を1つ増減して、範囲内に収める
void Change(int& value, int delta, int min, int max) {
	value += delta;
	if (value < min) {
		value = min;
	}
	if (value > max) {
		value = max;
	}
}

} // namespace

// 初期化
// ※ 前回選んだ設定はそのまま残す（タイトルに戻るたびに 5 / 3 に戻らない）
void TitleScene::Initialize() {
	selectedItem_ = 0;
	timer_ = 0;
	finished_ = false;
}

void TitleScene::Update() {
	timer_++;

	// 上下キーで項目選択（押した瞬間だけ反応）
	if (Input::Trigger(DIK_UP) || Input::Trigger(DIK_W)) {
		selectedItem_ = (selectedItem_ + kItemCount - 1) % kItemCount;
	}
	if (Input::Trigger(DIK_DOWN) || Input::Trigger(DIK_S)) {
		selectedItem_ = (selectedItem_ + 1) % kItemCount;
	}

	// 左右キーで数値変更
	int delta = 0;
	if (Input::Trigger(DIK_LEFT) || Input::Trigger(DIK_A)) {
		delta = -1;
	}
	if (Input::Trigger(DIK_RIGHT) || Input::Trigger(DIK_D)) {
		delta = 1;
	}

	if (delta != 0) {
		switch (selectedItem_) {
		case kItemRounds:
			Change(selectedRounds_, delta, kMinRounds, kMaxRounds);
			break;
		case kItemHp:
			Change(selectedLives_, delta, kMinLives, kMaxLives);
			break;
		case kItemStocks:
			Change(selectedStocks_, delta, kMinStocks, kMaxStocks);
			break;
		}
	}

	// SPACEで開始（タイトルに戻った直後の誤入力を防ぐ）
	if (timer_ > 10 && Input::JumpTrigger()) {
		finished_ = true;
	}
}

void TitleScene::Draw() {
	Novice::DrawBox(0, 0, 1280, 720, 0.0f, 0x24203FFF, kFillModeSolid);

	Novice::ScreenPrintf(560, 220, "DEATH LIFE");

	Novice::ScreenPrintf(510, 300, "%s ROUNDS : < %d >", selectedItem_ == kItemRounds ? ">" : " ", selectedRounds_);

	Novice::ScreenPrintf(510, 340, "%s HP     : < %d >", selectedItem_ == kItemHp ? ">" : " ", selectedLives_);

	Novice::ScreenPrintf(510, 380, "%s LIVES  : < %d >", selectedItem_ == kItemStocks ? ">" : " ", selectedStocks_);

	Novice::ScreenPrintf(440, 430, "TAKE DAMAGE TO GET A SKILL");
	Novice::ScreenPrintf(440, 450, "HP 0 = LOSE A LIFE, RETRY THE ROUND");

	Novice::ScreenPrintf(480, 490, "UP / DOWN : SELECT");

	Novice::ScreenPrintf(480, 520, "LEFT / RIGHT : CHANGE");

	Novice::ScreenPrintf(520, 570, "SPACE : START");
}

bool TitleScene::IsFinished() const { return finished_; }

int TitleScene::GetSelectedRounds() const { return selectedRounds_; }

int TitleScene::GetSelectedLives() const { return selectedLives_; }

int TitleScene::GetSelectedStocks() const { return selectedStocks_; }
