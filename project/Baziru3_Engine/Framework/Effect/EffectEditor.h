#pragma once

#include <string>
#include <vector>
#include "Vector.h"


struct EffectPreset
{
    //基本情報
    std::string name = "Effect_0";
    bool enabled = true; // 個別描画ON/OFFフラグ
    int emitCount = 15; //1回に出す量
    float lifeTime = 1.0f; //寿命
    float spawnRadius = 0.2f; //半径位置のばらつき半径

    //動き
    Vector3 baseVelocity = { 0.0f, 3.0f, 0.0f }; //基本の速度
    Vector3 velocitySpread = { 1.5f, 1.0f, 1.5f }; //速度のばらつき
    float gravity = 9.8f; //重力

    //見た目
    float startScale = 0.25f; //開始サイズ
    float endScale = 0.05f; //終了サイズ
    Vector4 startColor = { 1.0f, 0.85f, 0.2f, 1.0f }; //開始時の色
    Vector4 endColor = { 1.0f, 0.2f, 0.0f, 0.0f }; //終了時の色
};

class EffectEditor
{
    public:

    EffectEditor() = default;
    ~EffectEditor() = default;

    void Initialize();
    void Update(float deltaTime);
    void DrawImGui(); //ImGuiでEditorを描画するため
    void EmitPreset(const EffectPreset& preset, const Vector3& pos); //実際に描画させる

    // --- エディタで作ったエフェクトをJSONに保存・読み込み（コードを書かずにデータ化！） ---
    bool SaveToFile(const std::string& filePath = "Resources/effect_presets.json") const;
    bool LoadFromFile(const std::string& filePath = "Resources/effect_presets.json");

    private:
    std::vector<EffectPreset> presets_; //エフェクト一覧
    int selectedPresetIndex_ = 0; //現在選択中のプリセット
    Vector3 previewPosition_ = { -5.7f, 2.2f, -10.8f }; //テストする座標（初期カメラの正面）
    bool autoLoop_ = true; //自動ループ
    float loopInterval_ = 1.0f; //ループ間隔
    float loopTimer_ = 0.0f; //ループタイマー
    std::string statusMessage_; // Save / Load の結果表示用メッセージ
};