#pragma once
#include "KamataEngine.h"
#include <cstdint>
#include <vector>

// 効果音（SE）の種類
enum class SE {
	kShot,        // 弾の発射音
	kEnemyDeath,  // 敵がやられ演出を始めるとき
	kPlayerDeath, // プレイヤーが倒れたとき
	kLevelUp,     // レベルが上がったとき
	kEnemyHit,    // 敵に弾が当たったが、まだ倒れないとき
	kCount,
};

// 曲（BGM）の種類
enum class BGM {
	kTitle,    // タイトル画面
	kGame,     // ゲーム中（なくてもよい）
	kClear,    // クリア画面
	kGameOver, // ゲームオーバー画面
	kCount,
};

// 音の管理（ファイルの読み込みと再生）
//  音声ファイルのパスと音量は SoundManager.cpp の先頭の表で決める
//  ファイルがまだ無くてもエラーにならず、その音だけ鳴らない
class SoundManager {
public:
	static SoundManager* GetInstance();

	// KamataEngine::Initialize の後に1回呼ぶ。音声ファイルを読み込む
	void Initialize();

	// 毎フレーム1回呼ぶ（連続再生の制限と、鳴り終わった音の後始末）
	void Update();

	// 効果音を鳴らす
	void PlaySE(SE se);

	// 曲を流す。流れている曲は止める。すでに同じ曲が流れていれば何もしない
	void PlayBGM(BGM bgm);
	void StopBGM();

	// すべて止める（終了時）
	void StopAll();

private:
	SoundManager() = default;
	SoundManager(const SoundManager&) = delete;
	SoundManager& operator=(const SoundManager&) = delete;

	static constexpr uint32_t kInvalid = 0xFFFFFFFF;
	static constexpr int kSECount = static_cast<int>(SE::kCount);
	static constexpr int kBGMCount = static_cast<int>(BGM::kCount);

	uint32_t seHandles_[kSECount] = {};
	int seCooldown_[kSECount] = {};
	uint32_t bgmHandles_[kBGMCount] = {};

	std::vector<uint32_t> activeSEVoices_; // 再生中の効果音（鳴り終わったら後始末する）

	uint32_t bgmVoice_ = kInvalid;
	BGM currentBGM_ = BGM::kCount; // kCount = 何も流れていない
};
