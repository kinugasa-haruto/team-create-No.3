#include <imgui.h>
#include "System/Input.h"
#include "CameraController.h"
#include "Camera.h"
#include <Framework.h>

// 更新処理
void CameraController::Update(float elapsedTime)
{	

	// マウスカーソルの移動量を求める
	dx = Input::Instance().GetMouse().GetDeltaX();
	dy = Input::Instance().GetMouse().GetDeltaY();
	float ax = dx * sens;
	float ay = dy * sens;

	// カメラの回転速度
	float speed = rollSpeed * elapsedTime;

	angle.y += speed * ax;
	angle.x += speed * ay;

	// X軸のカメラ回転を制限
	if (angle.x > maxAngleX) angle.x = maxAngleX;
	if (angle.x < minAngleX) angle.x = minAngleX;

	// Y軸の回転値を-3.14～3.14に収まるようにする
	if (angle.y < -DirectX::XM_PI) angle.y += DirectX::XM_2PI;
	if (angle.y > DirectX::XM_PI) angle.y -= DirectX::XM_2PI;

	// カメラ回転値を回転行列変換
	DirectX::XMMATRIX Transform = DirectX::XMMatrixRotationRollPitchYaw(angle.x, angle.y, angle.z);

	// 回転行列から前方向ベクトルを取り出す
	DirectX::XMVECTOR Front = Transform.r[2];
	DirectX::XMFLOAT3 front;
	DirectX::XMStoreFloat3(&front, Front);

	// 注視点から後ろベクトル方向に一定距離離れたカメラ支店を求める
	DirectX::XMFLOAT3 eye;
	eye.x = target.x + -front.x * range;
	eye.y = target.y + -front.y * range;
	eye.z = target.z + -front.z * range;

	// カメラの始点と注視点を設定
	Camera::Instance().SetLookAt(eye, target, DirectX::XMFLOAT3(0, 1, 0));

	GamePad& gamePad = Input::Instance().GetGamePad();
	if (gamePad.GetButtonDown() & GamePad::BTN_A)
	{
		sCursor = !sCursor;
	}

	// カーソル表示
	if (sCursor)
	{
		while (ShowCursor(TRUE) < 0)
		{
			ShowCursor(TRUE);
		}
	}
	else
	{
		while (ShowCursor(FALSE) >= 0)
		{
			ShowCursor(FALSE);
		}
		Input::Instance().GetMouse().SetPosition(static_cast<float>(SCREEN_WIDTH) * 0.5f, static_cast<float>(SCREEN_HEIGHT) * 0.5f);
	}

}



void CameraController::DrawDebugGui()
{
	ImGui::Text("Mouse Settings");
	ImGui::SliderFloat("sensvility", &sens, 0, 1.0f);

	
}
