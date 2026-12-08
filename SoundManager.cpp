#include "SoundManager.h"
#include <Windows.h>
#include <filesystem>
#include <string>

using namespace KamataEngine;

namespace {

// ===================== 音の設定表 =====================
// path    : Resources フォルダからの相対パス（拡張子は書かない。.wav と .mp3 の両方を自動で探す）
// volume  : 音量（0.0〜1.0）
// cooldown: 同じ効果音を鳴らせる最短の間隔（フレーム）。0 なら制限なし
// loop    : 曲をくり返すか

struct SEInfo {
	const char* path;
	float volume;
	int cooldown;
};

// SE の enum と同じ順番で並べる
const SEInfo kSEInfo[] = {
    {"sound/se_shot", 0.4f, 0},         // kShot        弾の発射音
    {"sound/se_enemy_death", 0.6f, 3},  // kEnemyDeath  敵のやられ音（一度に倒しても割れないよう間隔を空ける）
    {"sound/se_player_death", 0.8f, 0}, // kPlayerDeath プレイヤーの死亡音
    {"sound/se_levelup", 0.8f, 0},      // kLevelUp     レベルアップ音
    {"sound/se_enemy_hit", 0.4f, 2},    // kEnemyHit    敵に弾が当たった音（倒れないとき）
};

struct BGMInfo {
	const char* path;
	float volume;
	bool loop;
};

// BGM の enum と同じ順番で並べる
const BGMInfo kBGMInfo[] = {
    {"sound/bgm_title", 0.5f, true},    // kTitle    タイトル画面
    {"sound/bgm_game", 0.5f, true},     // kGame     ゲーム中
    {"sound/bgm_clear", 0.5f, true},    // kClear    クリア画面
    {"sound/bgm_gameover", 0.5f, true}, // kGameOver ゲームオーバー画面
};

// 読み込める拡張子（先に書いたものが優先）
const char* const kExtensions[] = {".wav", ".mp3"};

// 拡張子なしの名前から、実際にあるファイルを探す。見つかれば拡張子つきのパスを返す（無ければ空文字）
std::string FindSoundFile(const char* basePath) {
	for (const char* ext : kExtensions) {
		std::string path = std::string(basePath) + ext;
		if (std::filesystem::exists(std::string("Resources/") + path)) {
			return path;
		}
	}
	return "";
}

void LogMissing(const char* basePath) {
	std::string msg = std::string("[Sound] 音声ファイルが見つかりません（この音は鳴りません）: Resources/") + basePath + ".wav または .mp3\n";
	OutputDebugStringA(msg.c_str());
}

} // namespace

SoundManager* SoundManager::GetInstance() {
	static SoundManager instance;
	return &instance;
}

void SoundManager::Initialize() {
	Audio* audio = Audio::GetInstance();

	for (int i = 0; i < kSECount; ++i) {
		seCooldown_[i] = 0;
		std::string file = FindSoundFile(kSEInfo[i].path);
		if (!file.empty()) {
			seHandles_[i] = audio->LoadWave(file);
		} else {
			seHandles_[i] = kInvalid;
			LogMissing(kSEInfo[i].path);
		}
	}

	for (int i = 0; i < kBGMCount; ++i) {
		std::string file = FindSoundFile(kBGMInfo[i].path);
		if (!file.empty()) {
			bgmHandles_[i] = audio->LoadWave(file);
		} else {
			bgmHandles_[i] = kInvalid;
			LogMissing(kBGMInfo[i].path);
		}
	}

	activeSEVoices_.clear();
	bgmVoice_ = kInvalid;
	currentBGM_ = BGM::kCount;
}

void SoundManager::Update() {
	// 連続再生の制限を進める
	for (int& cooldown : seCooldown_) {
		if (cooldown > 0) {
			--cooldown;
		}
	}

	// 鳴り終わった効果音を後始末する（放っておくと再生用のデータがたまり続けるため）
	Audio* audio = Audio::GetInstance();
	for (size_t i = 0; i < activeSEVoices_.size();) {
		if (!audio->IsPlaying(activeSEVoices_[i])) {
			audio->StopWave(activeSEVoices_[i]);
			activeSEVoices_.erase(activeSEVoices_.begin() + i);
		} else {
			++i;
		}
	}
}

void SoundManager::PlaySE(SE se) {
	int index = static_cast<int>(se);
	if (index < 0 || index >= kSECount) {
		return;
	}
	// ファイルが無い、または再生の間隔制限中なら鳴らさない
	if (seHandles_[index] == kInvalid || seCooldown_[index] > 0) {
		return;
	}

	uint32_t voice = Audio::GetInstance()->PlayWave(seHandles_[index], false, kSEInfo[index].volume);
	activeSEVoices_.push_back(voice);
	seCooldown_[index] = kSEInfo[index].cooldown;
}

void SoundManager::PlayBGM(BGM bgm) {
	int index = static_cast<int>(bgm);
	if (index < 0 || index >= kBGMCount) {
		return;
	}

	// すでに同じ曲が流れていれば、そのまま
	if (currentBGM_ == bgm && bgmVoice_ != kInvalid) {
		return;
	}

	StopBGM();

	// ファイルが無ければ無音にする
	if (bgmHandles_[index] == kInvalid) {
		return;
	}

	bgmVoice_ = Audio::GetInstance()->PlayWave(bgmHandles_[index], kBGMInfo[index].loop, kBGMInfo[index].volume);
	currentBGM_ = bgm;
}

void SoundManager::StopBGM() {
	if (bgmVoice_ != kInvalid) {
		Audio::GetInstance()->StopWave(bgmVoice_);
		bgmVoice_ = kInvalid;
	}
	currentBGM_ = BGM::kCount;
}

void SoundManager::StopAll() {
	StopBGM();

	Audio* audio = Audio::GetInstance();
	for (uint32_t voice : activeSEVoices_) {
		audio->StopWave(voice);
	}
	activeSEVoices_.clear();
}
