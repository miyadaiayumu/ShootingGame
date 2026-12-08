#include "Skydome.h"
#include <assert.h>

using namespace KamataEngine;

void Skydome::Initialize(Model* model, Camera* camera) {

	if (model == nullptr) {
		assert(model != nullptr);
	}

	if (camera == nullptr) {
		assert(camera != nullptr);
	}

	model_ = model;
	camera_ = camera;

	worldTransform_.Initialize();
}

void Skydome::Update() {

	// カメラ位置に追従
	worldTransform_.translation_ = camera_->translation_;

	// GPUへ転送
	worldTransform_.TransferMatrix();
}

void Skydome::Draw() { model_->Draw(worldTransform_, *camera_); }