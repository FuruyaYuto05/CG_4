#include "Object3d.h"
#include "Object3dCommon.h" 
#include <fstream>
#include <sstream>
#include <cassert>
#include "DirectXCommon.h"
#include "TextureManager.h"
#include "Model.h"
#include "ModelManager.h"

void Object3d::Initialize(Object3dCommon* object3dCommon)
{
    // 引数で受け取ったポインタをメンバ変数に記録する
    this->object3dCommon = object3dCommon;

    transform = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    cameraTransform = { {1.0f, 1.0f, 1.0f}, {0.3f, 0.0f, 0.0f}, {0.0f, 4.0f, -10.0f} };



    CreateTransformationMatrixData();

    CreateDirectionalLightData();

}



void Object3d::CreateTransformationMatrixData() {
    // 座標変換行列用のリソースを作る
    transformationMatrixResource = object3dCommon->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));

    // 書き込むためのアドレスを取得
    transformationMatrixResource->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData));

    // 単位行列で初期化しておく
    transformationMatrixData->WVP = Math::MakeIdentity4x4();
    transformationMatrixData->World = Math::MakeIdentity4x4();
    transformationMatrixData->WorldInverseTranspose = Math::MakeIdentity4x4();
}

void Object3d::CreateDirectionalLightData() {
    // 平行光源用のリソースを作る
    directionalLightResource = object3dCommon->GetDxCommon()->CreateBufferResource(sizeof(DirectionalLight));

    // 書き込むためのアドレスを取得
    directionalLightResource->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData));

    // デフォルト値の設定（白、下向き、輝度1.0など）
    directionalLightData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
    directionalLightData->direction = { 0.0f, -1.0f, 0.0f };
    directionalLightData->intensity = 1.0f;
}


// ... (既存のインクルード) ...

void Object3d::Update() {
    // 1. Transform から WorldMatrix を作る
    Math::Matrix4x4 worldMatrix = Math::MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);

    // 2. localMatrix を掛けた WorldMatrix を作る
    Math::Matrix4x4 worldMatrixWithLocal = Math::Multiply(localMatrix_, worldMatrix);

    // 3. cameraTransform から cameraMatrix を作る
    Math::Matrix4x4 cameraMatrix = Math::MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);

    // 4. cameraMatrix から viewMatrix を作る
    Math::Matrix4x4 viewMatrix = Math::Inverse(cameraMatrix);

    // 5. ProjectionMatrix を作る
    Math::Matrix4x4 projectionMatrix = Math::MakePerspectiveFovMatrix(
        0.45f,
        float(WinApp::kClientWidth) / float(WinApp::kClientHeight),
        0.1f,
        100.0f
    );

    // 6. WVP行列を計算して定数バッファに書き込む
    transformationMatrixData->WVP =
        Math::Multiply(worldMatrixWithLocal, Math::Multiply(viewMatrix, projectionMatrix));

    transformationMatrixData->World = worldMatrixWithLocal;

    transformationMatrixData->WorldInverseTranspose =
        Math::Transpose(Math::Inverse(worldMatrixWithLocal));
}

void Object3d::Draw() {
    ID3D12GraphicsCommandList* commandList = object3dCommon->GetDxCommon()->GetCommandList();

    //// 1. VertexBufferViewを設定
    //commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

    //// 2. マテリアルCBufferの場所を設定
    //commandList->SetGraphicsRootConstantBufferView(0, materialResource->GetGPUVirtualAddress());

    // 3. 座標変換行列CBufferの場所を設定
    commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource->GetGPUVirtualAddress());

    //// 4. SRVのDescriptorTableの先頭を設定 (テクスチャ)
    //commandList->SetGraphicsRootDescriptorTable(2, object3dCommon->GetDxCommon()->GetSRVGPUDescriptorHandle(modelData.material.textureIndex));

    // 5. 平行光源CBufferの場所を設定
    // (※ rootParameters の 3番目として追加されている想定です)
    commandList->SetGraphicsRootConstantBufferView(3, directionalLightResource->GetGPUVirtualAddress());

    if (model_) {
        model_->Draw();
    }

    //// 6. 描画！ (DrawCall)
    //commandList->DrawInstanced(UINT(modelData.vertices.size()), 1, 0, 0);

}

void Object3d::SetModel(const std::string& filePath) {
    model_ = ModelManager::GetInstance()->FindModel(filePath);
}