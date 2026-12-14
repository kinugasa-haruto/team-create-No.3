#include "Player.h"
#include "System/Input.h"
#include <imgui.h>
#include "Camera.h"
#include "EnemyManager.h"
#include "Collision.h"
#include "ProjectileStraight.h"
#include "ProjectileHoming.h"
#include "System/Audio.h"

// コンストラクタ
void Player::Initialize()
{
	model = new Model("Data/Model/TestEntyu/entyu_sample.mdl");

	// モデルが大きいのでスケーリング
	scale.x = scale.y = scale.z = 2.0f;

	// ヒットエフェクト読み込み
	hitEffect = new Effect("Data/Effect/Hit.efk");

	// ヒットSE読み込み
	hitSE = Audio::Instance().LoadAudioSource("Data/Sound/Hit.wav");
}

// デストラクタ
void Player::Finalize()
{
	delete hitSE;

	delete hitEffect;

	delete model;
}

// 更新処理
void Player::Update(float elapsedTime)
{
	// 移動入力処理
	InputMove(elapsedTime);

	// ジャンプ入力処理
	InputJump();

	// 弾丸入力処理
	InputProjectile();

	// 速力更新処理
	UpdateVelocity(elapsedTime);

	// 弾丸更新処理
	projectileManager.Update(elapsedTime);

	// プレイヤーと敵との衝突処理
	CollisionPlayerVsEnemies();

	// 弾丸と敵の衝突処理
	CollisionProjectileVsEnemies();

	// オブジェクト行列を更新
	UpdateTransform();

	// モデル行列更新
	model->UpdateTransform();
}

// 着地したときに呼ばれる
void Player::OnLanding()
{
	jumpCount = jumpLimit;
}

// ジャンプ入力処理
void Player::InputJump()
{
	// ボタン入力でジャンプ（ジャンプ回数制限付き）
	GamePad& gamePad = Input::Instance().GetGamePad();
	if (gamePad.GetButtonDown() & GamePad::BTN_SPACE)
	{
		if (jumpCount <= 0) return;
		Jump(jumpSpeed);
		jumpCount--;
	}
}

// 移動入力処理
void Player::InputMove(float elapsedTime)
{
	// 進行ベクトル取得
	DirectX::XMFLOAT3 moveVec = GetMoveVec();

	// 移動処理
	Move(elapsedTime, moveVec.x, moveVec.z, moveSpeed);

	// 旋回処理
	Turn(elapsedTime, moveVec.x, moveVec.z, turnSpeed);
}

// 弾丸入力処理
void Player::InputProjectile()
{
	GamePad& gamePad = Input::Instance().GetGamePad();

	// 直進弾丸発射
	if (gamePad.GetButtonDown() & GamePad::BTN_X)
	{
		float length = sqrtf(transform._31 * transform._31 + transform._33 * transform._33);
		float FrontX = transform._31 / length;
		float FrontZ = transform._33 / length;
		// 前方向
		DirectX::XMFLOAT3 dir;
		dir.x = FrontX;
		dir.y = 0;
		dir.z = FrontZ;
		// 発射位置 (プレイヤーの腰当たり)
		DirectX::XMFLOAT3 pos;
		pos.x = position.x + FrontX;
		pos.y = position.y + 0.8f;
		pos.z = position.z + FrontZ;
		// 発射
		ProjectileStraight* projectile = new ProjectileStraight(&projectileManager);
		projectile->Launch(dir, pos);
		
	}

	// 追尾弾丸発射
	if (gamePad.GetButtonDown() & GamePad::BTN_Y)
	{
		float length = sqrtf(transform._31 * transform._31 + transform._33 * transform._33);
		float FrontX = transform._31 / length;
		float FrontZ = transform._33 / length;

		// 前方向
		DirectX::XMFLOAT3 dir;
		dir.x = FrontX;
		dir.y = 0;
		dir.z = FrontZ;

		// 発射位置 (プレイヤーの腰当たり)
		DirectX::XMFLOAT3 pos;
		pos.x = position.x + FrontX;
		pos.y = position.y + 0.5f;
		pos.z = position.z + FrontZ;

		// ターゲット（デフォルトではプレイヤーの前方
		DirectX::XMFLOAT3 target;
		target.x = position.x + FrontX * 50;
		target.y = position.y + 0.5f;
		target.z = position.z + FrontZ * 50;

		// 一番近くの敵をターゲットにする
		float dist = FLT_MAX;
		EnemyManager& enemyManager = EnemyManager::Instance();
		int enemyCount = enemyManager.GetEnemyCount();
		for (int i = 0; i < enemyCount; i++)
		{
			Enemy* enemy = enemyManager.GetEnemy(i);
			if (enemy->GetHealth() <= 0) continue;
			DirectX::XMVECTOR PositionA = DirectX::XMLoadFloat3(&position);
			DirectX::XMVECTOR PositionB = DirectX::XMLoadFloat3(&enemy->GetPosition());
			DirectX::XMVECTOR Vec = DirectX::XMVectorSubtract(PositionB, PositionA);
			DirectX::XMVECTOR Length = DirectX::XMVector3Length(Vec);
			float length;
			DirectX::XMStoreFloat(&length, Length);

			if (length < dist)
			{
				dist = length;
				target = enemy->GetPosition();
			}

		}

		// 発射
		ProjectileHoming* projectile = new ProjectileHoming(&projectileManager);
		projectile->Launch(dir, pos, target);

	}
}

// 描画処理
void Player::Render(const RenderContext& rc, ModelRenderer* renderer)
{
	renderer->Render(rc, transform, model, ShaderId::Lambert);

	// 弾丸描画処理
	projectileManager.Render(rc, renderer);
}

// スティック入力値から移動ベクトルを取得
DirectX::XMFLOAT3 Player::GetMoveVec() const
{
	// 入力情報を取得
	GamePad& gamePad = Input::Instance().GetGamePad();
	float ax = gamePad.GetAxisLX();
	float ay = gamePad.GetAxisLY();

	//カメラ方向とスティックの入力値によって進行方向を計算する
	Camera& camera = Camera::Instance();
	const DirectX::XMFLOAT3& cameraRight = camera.GetRight();
	const DirectX::XMFLOAT3& cameraFront = camera.GetFront();

	// 移動ベクトルはXZ水面に平行なベクトルになるようにする

	// カメラ右方向ベクトルをXZ単位ベクトルに変換
	float cameraRightX = cameraRight.x;
	float cameraRightZ = cameraRight.z;
	float cameraRightLength = sqrtf(cameraRightX * cameraRightX + cameraRightZ * cameraRightZ);
	if (cameraRightLength > 0.0f)
	{
		// 単位ベクトル化
		cameraRightX /= cameraRightLength;
		cameraRightZ /= cameraRightLength;
	}

	// カメラ前方向ベクトルをXZ単位ベクトルに変換
	float cameraFrontX = cameraFront.x;
	float cameraFrontZ = cameraFront.z;
	float cameraFrontLength = sqrtf(cameraFrontX * cameraFrontX + cameraFrontZ * cameraFrontZ);
	if (cameraFrontLength > 0.0f)
	{
		// 単位ベクトル化
		cameraFrontX /= cameraFrontLength;
		cameraFrontZ /= cameraFrontLength;
	}

	// スティックの水平移動地をカメラ右方向に反映し、
	// スティックの垂直入力値をカメラ前方向に反映し、
	// 進行ベクトルを計算する
	DirectX::XMFLOAT3 vec;
	vec.x = ay * cameraFrontX + ax * cameraRightX;//(ax * cameraRightX) + (ay * cameraRightZ);
	vec.z = ay * cameraFrontZ + ax * cameraRightZ; //(ax * cameraFrontX) + (ay * cameraFrontZ);
	// Y軸方向には移動しない
	vec.y = 0.0f;

	return vec;

}

// 弾丸と敵の衝突処理
void Player::CollisionProjectileVsEnemies()
{
	EnemyManager& enemyManager = EnemyManager::Instance();

	// すべての弾丸とすべての敵を総当たりで衝突処理
	int projectileCount = projectileManager.GetProjectileCount();
	int enemyCount = enemyManager.GetEnemyCount();
	for (int i = 0; i < projectileCount; i++)
	{
		Projectile* projectile = projectileManager.GetProjectile(i);

		for (int j = 0; j < enemyCount; j++)
		{
			Enemy* enemy = enemyManager.GetEnemy(j);

			// 衝突処理
			DirectX::XMFLOAT3 outPosition;
			if (Collision::IntersectSphereVsCylinder(
				projectile->GetPosition(),
				projectile->GetRadius(),
				enemy->GetPosition(),
				enemy->GetRadius(),
				enemy->GetHeight(),
				outPosition))
			{
				// ダメージを与える
				if (enemy->ApplyDamage(1, 0.5f))
				{
					// 吹き飛ばす
					{
						DirectX::XMFLOAT3 impulse;
						impulse = projectile->GetDirection();
						impulse.x *= 10;
						impulse.y *= 10;
						impulse.z *= 10;
						enemy->AddImpulse(impulse);
					}

					// ヒットエフェクト再生
					{
						DirectX::XMFLOAT3 e = enemy->GetPosition();
						e.y += enemy->GetHeight() * 0.5f;
						hitEffect->Play(e);
					}

					// ヒットSE再生
					{
						hitSE->Play(false);
					}

					// 弾丸破壊
					projectile->Destroy();
				}
			}
		}
	}
}

// プレイヤーとエネミーとの衝突処理
void Player::CollisionPlayerVsEnemies()
{
	EnemyManager& enemyManager = EnemyManager::Instance();

	// すべての敵と総当たりで衝突処理
	int enemyCount = enemyManager.GetEnemyCount();

	for (int i = 0; i < enemyCount; i++)
	{
		Enemy* enemy = enemyManager.GetEnemy(i);

		// 衝突処理
		DirectX::XMFLOAT3 outPosition;
		if (Collision::IntersectCylinderVsCylinder(
			position, 
			radius, 
			height,
			enemy->GetPosition(), 
			enemy->GetRadius(), 
			enemy->GetHeight(),
			outPosition))
		{
			DirectX::XMVECTOR P = DirectX::XMLoadFloat3(&position);
			DirectX::XMVECTOR E = DirectX::XMLoadFloat3(&enemy->GetPosition());
			DirectX::XMVECTOR V = DirectX::XMVectorSubtract(P, E);
			DirectX::XMVECTOR N = DirectX::XMVector3Normalize(V);
			DirectX::XMFLOAT3 normal;
			DirectX::XMStoreFloat3(&normal, N);
			if (normal.y > 0.6f)
			{
				velocity.y = 6.0f;
			}
			else
			{
				enemy->SetPosition(outPosition);
	
			}
		}
	}
}

// デバッグプリミティブ描画
void Player::RenderDebugPrimitive(const RenderContext& rc, ShapeRenderer* renderer)
{
	// 基底クラスの関数呼び出し
	Character::RenderDebugPrimitive(rc, renderer);

	// 弾丸デバッグプリミティブ描画
	projectileManager.RenderDebugPrimitive(rc, renderer);
}

// デバッグ用GUI描画
void Player::DrawDebugGUI()
{
	
	// トランスフォーム
	if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
	{
		// 位置
		ImGui::InputFloat3("Position", &position.x);
		// 回転
		DirectX::XMFLOAT3 a;
		a.x = DirectX::XMConvertToDegrees(angle.x);
		a.y = DirectX::XMConvertToDegrees(angle.y);
		a.z = DirectX::XMConvertToDegrees(angle.z);
		ImGui::InputFloat3("Angle", &a.x);
		angle.x = DirectX::XMConvertToRadians(a.x);
		angle.y = DirectX::XMConvertToRadians(a.y);
		angle.z = DirectX::XMConvertToRadians(a.z);
		//スケール
		ImGui::InputFloat3("Scale", &scale.x);
	}
	
}