#pragma once

#include <DirectXMath.h>

// カメラコントローラー
class CameraController
{
public:
	// 更新処理
	void Update(float elapsedTime);

	// ターゲット位置設定
	void SetTarget(const DirectX::XMFLOAT3& target) { this->target = target; }

	// IMGUI表示
	void DrawDebugGui();

private:
	DirectX::XMFLOAT3	target = { 0, 0, 0 }; // 注視点
	DirectX::XMFLOAT3	angle = { 0, 0, 0 };  // 回転角度
	float rollSpeed = DirectX::XMConvertToRadians(90);  //回転速度
	float				range = 10.0f; //距離

	float sens = 0.04f;
	BOOL sCursor = FALSE;

	float dx, dy;

	float maxAngleX = DirectX::XMConvertToRadians(45);
	float minAngleX = DirectX::XMConvertToRadians(-45);
};