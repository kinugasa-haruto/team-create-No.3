#include "System/Graphics.h"
#include "SceneGame.h"
#include "Camera.h"
#include "CameraController.h"
#include "EnemyManager.h"
#include "Player.h"
#include "EffectManager.h"
#include <imgui.h>

// 初期化
void SceneGame::Initialize()
{
	// ステージ初期化
	stage = new Stage();

	// プレイヤー初期化
	Player::Instance().Initialize();

	// カメラ初期設定
	Graphics& graphics = Graphics::Instance();
	Camera& camera = Camera::Instance();
	camera.SetLookAt(
		DirectX::XMFLOAT3(0, 10, -10),	// カメラの視点（位置）
		DirectX::XMFLOAT3(0, 0, 0),	// カメラの注視点（ターゲット）
		DirectX::XMFLOAT3(0, 1, 0)	// 上方向
	);
	camera.SetPerspectiveFov(
		DirectX::XMConvertToRadians(45), // 視野角
		graphics.GetScreenWidth() / graphics.GetScreenHeight(),	// 画面縦横比率
		0.1f, // クリップ距離（近）
		1000.0f // クリップ距離（遠）
	);

	// カメラコントローラー初期化
	cameraController = new CameraController();
	

}

// 終了化
void SceneGame::Finalize()
{

	// プレイヤー終了化
	if (cameraController != nullptr)
	{
		delete cameraController;
		cameraController = nullptr;
	}

	// ステージ終了か
	if (stage != nullptr)
	{
		delete stage;
		stage = nullptr;
	}

	// プレイヤー終了化
	Player::Instance().Finalize();
}

// 更新処理
void SceneGame::Update(float elapsedTime)
{
	// カメラコントローラー更新処理
	DirectX::XMFLOAT3 target = Player::Instance().GetPosition();
	target.y += 0.5f;
	cameraController->SetTarget(target);
	cameraController->Update(elapsedTime);

	// ステージ更新処理
	stage->Update(elapsedTime);

	// プレイヤー更新処理
	Player::Instance().Update(elapsedTime);


	// エフェクト更新処理
	EffectManager::Instance().Update(elapsedTime);
}

// 描画処理
void SceneGame::Render()
{
	Graphics& graphics = Graphics::Instance();
	ID3D11DeviceContext* dc = graphics.GetDeviceContext();
	ShapeRenderer* shapeRenderer = graphics.GetShapeRenderer();
	ModelRenderer* modelRenderer = graphics.GetModelRenderer();

	// 描画準備
	RenderContext rc;
	rc.deviceContext = dc;
	rc.lightDirection = { 0.0f, -1.0f, 0.0f };	// ライト方向（下方向）
	rc.renderState = graphics.GetRenderState();

	// カメラパラメータ設定
	Camera& camera = Camera::Instance();
	rc.view = camera.GetView();
	rc.projection = camera.GetProjection();


	// 3Dモデル描画
	{
		// ステージ描画
		stage->Render(rc, modelRenderer);

		// プレイヤー描画
		Player::Instance().Render(rc, modelRenderer);


		// エフェクト描画
		EffectManager::Instance().Render(rc.view, rc.projection);
	}

	// 3Dデバッグ描画
	{
		// プレイヤープリミティブ描画
		Player::Instance().RenderDebugPrimitive(rc, shapeRenderer);

		// デバッグプリミティブ描画
		EnemyManager::Instance().RenderDebugPrimitive(rc, shapeRenderer);
	}

	// 2Dスプライト描画
	{

	}
}

// GUI描画
void SceneGame::DrawGUI()
{
	ImVec2 pos = ImGui::GetMainViewport()->GetWorkPos();
	ImGui::SetNextWindowPos(ImVec2(pos.x + 10, pos.y + 10), ImGuiCond_Once);
	ImGui::SetNextWindowSize(ImVec2(300, 300), ImGuiCond_FirstUseEver);

	ImGui::Begin("Settings", nullptr, ImGuiWindowFlags_None);

	// プレイヤーデバッグ描画
	Player::Instance().DrawDebugGUI();
	cameraController->DrawDebugGui();
	ImGui::End();
}
