#include "ProjectileHoming.h"

// コンストラクタ
ProjectileHoming::ProjectileHoming(ProjectileManager* manager) : Projectile(manager)
{
	model = new Model("Data/Model/Sword/Sword.mdl");

	// 表示サイズを調整
	scale.x = scale.y = scale.z = 3.0f;
}

// デストラクタ
ProjectileHoming::~ProjectileHoming()
{
	delete model;
}

// 更新処理
void ProjectileHoming::Update(float elapsedTime)
{
	//寿命処理
	lifeTimer -= 1 * elapsedTime;
	if (lifeTimer < 0)
	{
		// 自分を削除
		Destroy();
	}

	// 移動
	{
		float moveSpeed = this->moveSpeed * elapsedTime;
		position.x += direction.x * moveSpeed;
		position.y += direction.y * moveSpeed;
		position.z += direction.z * moveSpeed;
	}

	// 旋回
	{
		float turnSpeed = this->turnSpeed * elapsedTime;

		// ターゲットまでのベクトルを算出
		DirectX::XMVECTOR Position = DirectX::XMLoadFloat3(&position);
		DirectX::XMVECTOR Target = DirectX::XMLoadFloat3(&target);
		DirectX::XMVECTOR Vec = DirectX::XMVectorSubtract(Target, Position);

		// ゼロベクトル出ないなら回転処理
		DirectX::XMVECTOR LengthSq = DirectX::XMVector3LengthSq(Vec);
		float lengthSq;
		DirectX::XMStoreFloat(&lengthSq, LengthSq);
		if (lengthSq > 0.00001f)
		{
			// ターゲットまでのベクトルを単位ベクトル化
			Vec = DirectX::XMVector3Normalize(Vec);

			// 向いている方向ベクトルを算出
			DirectX::XMVECTOR Direction = DirectX::XMLoadFloat3(&direction);
			Direction = DirectX::XMVector3Normalize(Direction);

			// 向いている方向ベクトルとターゲットまでのベクトルの内積（角度）を算出
			DirectX::XMVECTOR Dot = DirectX::XMVector3Dot(Direction, Vec);

			float dot;
			DirectX::XMStoreFloat(&dot, Dot);

			// 2つの単位ベクトルの角度が小さいほど
			// 1.0に近づくという性質を利用して回転速度を調整する
			//dot = DirectX::XMVectorGetX(Dot);
			float rot = 1.0f - dot;
			if (rot > turnSpeed) rot = turnSpeed;
			float angle = acosf(dot);

			// 回転角度があるなら回転処理をする
			if (fabsf(rot) > 0.0001f)
			{
				// 回転軸を算出
				DirectX::XMVECTOR Axis = DirectX::XMVector3Cross(Direction, Vec);
				Axis = DirectX::XMVector3Normalize(Axis);

				// 回転軸と回転量から回転行列を算出
				DirectX::XMVECTOR Rotation = DirectX::XMQuaternionRotationAxis(Axis, rot);

				// 現在の方向を回転させる
				Direction = DirectX::XMVector3Rotate(Direction, Rotation);

				DirectX::XMStoreFloat3(&direction, Direction);
			}

		}
	}

	// オブジェクト行列を更新
	UpdateTransform();

	// モデル行列更新
	model->UpdateTransform();

}

// 描画処理
void ProjectileHoming::Render(const RenderContext& rc, ModelRenderer* renderer)
{
	renderer->Render(rc, transform, model, ShaderId::Lambert);
}

// 発射
void ProjectileHoming::Launch(const DirectX::XMFLOAT3& direction, const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT3& target)
{
	this->direction = direction;
	this->position = position;
	this->target = target;

	UpdateTransform();
}


