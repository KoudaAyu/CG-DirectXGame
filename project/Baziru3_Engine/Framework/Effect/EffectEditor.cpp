#include "EffectEditor.h"
#include "ParticleManager.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <nlohmann/json.hpp>
#include <random>

#ifdef USE_IMGUI
#include <imgui.h>
#endif

void EffectEditor::Initialize()
{
    presets_.clear();
    // 起動時にまず保存済みJSONがあれば自動で読み込む！無ければ初期プリセットを1個作る
    if (!LoadFromFile())
    {
        presets_.push_back(EffectPreset{});
        statusMessage_ = "Ready (Default Preset)";
    }
}

void EffectEditor::Update(float deltaTime)
{
    if (!autoLoop_ || presets_.empty())
    {
        return;
    }

    loopTimer_ += deltaTime;
    if (loopTimer_ >= loopInterval_)
    {
        loopTimer_ = 0.0f;

        for (const auto& preset : presets_)
        {
            if (preset.enabled) EmitPreset(preset, previewPosition_);
        }
    }
}

void EffectEditor::DrawImGui()
{
#ifdef USE_IMGUI
    ImGui::Begin("Effect Editor");

    // --- 0. JSON 保存 / 読み込みツールバー ---
    if (ImGui::Button("Save JSON"))
    {
        SaveToFile();
    }
    ImGui::SameLine();
    if (ImGui::Button("Load JSON"))
    {
        LoadFromFile();
    }
    if (!statusMessage_.empty())
    {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.4f, 0.95f, 0.6f, 1.0f), "%s", statusMessage_.c_str());
    }

    ImGui::Separator();

    // --- 1. エフェクト追加・複製・削除ボタン ---
    if (ImGui::Button("+ Add Effect"))
    {
        EffectPreset newPreset{};
        newPreset.name = "Effect_" + std::to_string(presets_.size());

        presets_.push_back(newPreset); 
        selectedPresetIndex_ = static_cast<int>(presets_.size()) - 1;
    }

    ImGui::SameLine();
    if (ImGui::Button("Duplicate (複製)"))
    {
        if (!presets_.empty() && selectedPresetIndex_ >= 0 && selectedPresetIndex_ < static_cast<int>(presets_.size()))
        {
            // =========================================================================
            // TODO [Lv.3 - 1]: 現在選択中のプリセット (presets_[selectedPresetIndex_]) を
            //                  コピーして新しい変数 copy を作り、
            //                  1. copy.name の末尾に "_Copy" を足す
            //                  2. presets_ の末尾に追加 (push_back) する
            //                  3. selectedPresetIndex_ を新しく追加した末尾の番号に更新する
            //                  の3ステップを自分の手で書いてみよう！（上の + Add Effect も参考に！）
            // =========================================================================

            Effect_copy = presets_[selectedPresetIndex_];
            Effect_copy.name = "Copy_" + std::to_string(presets_.end()) 

            presets_.push_back();
            selectedPresetIndex_ = static_cast<int>(presets_.size()) - 1;
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Delete (削除)"))
    {
        // 最低1個は残すため、2個以上あるときだけ削除できるようにする
        if (presets_.size() > 1 && selectedPresetIndex_ >= 0 && selectedPresetIndex_ < static_cast<int>(presets_.size()))
        {
            // =========================================================================
            // TODO [Lv.3 - 2]: presets_ から selectedPresetIndex_ 番目の要素を削除しよう！
            // （ヒント1: presets_.erase(presets_.begin() + selectedPresetIndex_); で削除できる）
            // （ヒント2: 末尾の要素を消したときに selectedPresetIndex_ が範囲外にならないよう、
            //            if (selectedPresetIndex_ >= static_cast<int>(presets_.size()))
            //                selectedPresetIndex_ = static_cast<int>(presets_.size()) - 1;
            //            のように補正しよう！）
            // =========================================================================

        }
    }

    ImGui::Separator();

    // --- 2. エフェクト一覧リスト（クリックで切り替え ＆ 個別ON/OFF） ---
    ImGui::Text("Effect List (Hierarchy):");
    for (int i = 0; i < static_cast<int>(presets_.size()); ++i)
    {
        std::string checkId = "##enable_" + std::to_string(i);
        ImGui::Checkbox(checkId.c_str(), &presets_[i].enabled);
        ImGui::SameLine();

        const bool isSelected = (selectedPresetIndex_ == i);
        if (ImGui::Selectable(presets_[i].name.c_str(), isSelected))
        {
            selectedPresetIndex_ = i;
        }
    }

    ImGui::Separator();

    // --- 3. 再生コントロール & パラメータ調整スライダー ---
    if (!presets_.empty() && selectedPresetIndex_ >= 0 && selectedPresetIndex_ < static_cast<int>(presets_.size()))
    {
        EffectPreset& cur = presets_[selectedPresetIndex_];

        if (ImGui::Button("Play Once"))
        {
            EmitPreset(cur, previewPosition_);
        }
        ImGui::SameLine();
        ImGui::Checkbox("Auto Loop", &autoLoop_);
        ImGui::SliderFloat("Loop Interval", &loopInterval_, 0.1f, 3.0f);
        ImGui::DragFloat3("Preview Pos", &previewPosition_.x, 0.1f);

        ImGui::Separator();
        ImGui::Text("Inspector:");

        // エディタ上でエフェクト名を自由に変更できる入力欄 (ImGui::InputText)
        char nameBuf[64]{};
        strncpy_s(nameBuf, sizeof(nameBuf), cur.name.c_str(), _TRUNCATE);
        if (ImGui::InputText("Effect Name", nameBuf, sizeof(nameBuf)))
        {
            cur.name = nameBuf;
        }

        ImGui::SliderInt("Emit Count", &cur.emitCount, 1, 100);
        ImGui::SliderFloat("Life Time", &cur.lifeTime, 0.1f, 5.0f);
        ImGui::SliderFloat("Spawn Radius", &cur.spawnRadius, 0.0f, 5.0f);
        ImGui::DragFloat3("Base Velocity", &cur.baseVelocity.x, 0.1f);
        ImGui::DragFloat3("Velocity Spread", &cur.velocitySpread.x, 0.1f);

        ImGui::SliderFloat("Gravity", &cur.gravity, -10.0f, 20.0f);
        ImGui::SliderFloat("Start Scale", &cur.startScale, 0.01f, 3.0f);
        ImGui::SliderFloat("End Scale", &cur.endScale, 0.01f, 3.0f);
        ImGui::ColorEdit4("Start Color", &cur.startColor.x);
        ImGui::ColorEdit4("End Color", &cur.endColor.x);
    }

    ImGui::End();
#endif
}

bool EffectEditor::SaveToFile(const std::string& filePath) const
{
    nlohmann::json root;
    root["previewPosition"] = { previewPosition_.x, previewPosition_.y, previewPosition_.z };
    root["autoLoop"] = autoLoop_;
    root["loopInterval"] = loopInterval_;

    nlohmann::json arr = nlohmann::json::array();
    for (const auto& p : presets_)
    {
        nlohmann::json jp;
        jp["name"] = p.name;
        jp["enabled"] = p.enabled;
        jp["emitCount"] = p.emitCount;
        jp["lifeTime"] = p.lifeTime;
        jp["spawnRadius"] = p.spawnRadius;
        jp["baseVelocity"] = { p.baseVelocity.x, p.baseVelocity.y, p.baseVelocity.z };
        jp["velocitySpread"] = { p.velocitySpread.x, p.velocitySpread.y, p.velocitySpread.z };

        // =========================================================================
        // TODO [Lv.3 - 3]: 上の書き方を参考にして、JSONオブジェクト jp に
        //                  "gravity" (p.gravity),
        //                  "startScale" (p.startScale),
        //                  "endScale" (p.endScale)
        //                  の3つを保存する3行を自分の手で書いてみよう！
        // =========================================================================


        jp["startColor"] = { p.startColor.x, p.startColor.y, p.startColor.z, p.startColor.w };
        jp["endColor"] = { p.endColor.x, p.endColor.y, p.endColor.z, p.endColor.w };
        arr.push_back(jp);
    }
    root["presets"] = arr;

    std::ofstream ofs(filePath);
    if (!ofs.is_open())
    {
        const_cast<EffectEditor*>(this)->statusMessage_ = "Save Failed!";
        return false;
    }
    ofs << root.dump(4);
    const_cast<EffectEditor*>(this)->statusMessage_ = "Saved to JSON!";
    return true;
}

bool EffectEditor::LoadFromFile(const std::string& filePath)
{
    std::ifstream ifs(filePath);
    if (!ifs.is_open())
    {
        return false;
    }

    try
    {
        nlohmann::json root;
        ifs >> root;

        if (root.contains("previewPosition") && root["previewPosition"].is_array() && root["previewPosition"].size() == 3)
        {
            previewPosition_ = { root["previewPosition"][0], root["previewPosition"][1], root["previewPosition"][2] };
        }
        autoLoop_ = root.value("autoLoop", autoLoop_);
        loopInterval_ = root.value("loopInterval", loopInterval_);

        if (root.contains("presets") && root["presets"].is_array() && !root["presets"].empty())
        {
            presets_.clear();
            for (const auto& jp : root["presets"])
            {
                EffectPreset p{};
                p.name = jp.value("name", p.name);
                p.enabled = jp.value("enabled", p.enabled);
                p.emitCount = jp.value("emitCount", p.emitCount);
                p.lifeTime = jp.value("lifeTime", p.lifeTime);
                p.spawnRadius = jp.value("spawnRadius", p.spawnRadius);
                if (jp.contains("baseVelocity") && jp["baseVelocity"].size() == 3)
                    p.baseVelocity = { jp["baseVelocity"][0], jp["baseVelocity"][1], jp["baseVelocity"][2] };
                if (jp.contains("velocitySpread") && jp["velocitySpread"].size() == 3)
                    p.velocitySpread = { jp["velocitySpread"][0], jp["velocitySpread"][1], jp["velocitySpread"][2] };
                p.gravity = jp.value("gravity", p.gravity);
                p.startScale = jp.value("startScale", p.startScale);
                p.endScale = jp.value("endScale", p.endScale);
                if (jp.contains("startColor") && jp["startColor"].size() == 4)
                    p.startColor = { jp["startColor"][0], jp["startColor"][1], jp["startColor"][2], jp["startColor"][3] };
                if (jp.contains("endColor") && jp["endColor"].size() == 4)
                    p.endColor = { jp["endColor"][0], jp["endColor"][1], jp["endColor"][2], jp["endColor"][3] };
                presets_.push_back(p);
            }
            selectedPresetIndex_ = 0;
            statusMessage_ = "Loaded JSON!";
            return true;
        }
    }
    catch (...)
    {
        statusMessage_ = "JSON Load Error!";
    }
    return false;
}

void EffectEditor::EmitPreset(const EffectPreset& preset, const Vector3& pos)
{
    ParticleManager* pm = ParticleManager::GetInstance();
    if (!pm)
    {
        return;
    }

    std::mt19937& rng = pm->GetRandomEngine();
    std::uniform_real_distribution<float> unitDist(-1.0f, 1.0f);

    std::list<ParticleManager::Particle> newParticles;

    for (int i = 0; i < preset.emitCount; ++i)
    {
        ParticleManager::Particle p{};
    
        // 1. 発生位置（基準位置 pos + ランダムなズレ * spawnRadius）
        Vector3 offset = {
            unitDist(rng) * preset.spawnRadius,
            unitDist(rng) * preset.spawnRadius,
            unitDist(rng) * preset.spawnRadius
        };
        p.transform.SetTranslate(pos + offset);
        p.transform.SetRotate({ 0.0f, 0.0f, 0.0f });
        p.transform.SetScale({ preset.startScale, preset.startScale, preset.startScale });
    
        // 2. 初速（baseVelocity + ランダムなズレ * velocitySpread）
        p.velocity = {
            preset.baseVelocity.x + unitDist(rng) * preset.velocitySpread.x,
            preset.baseVelocity.y + unitDist(rng) * preset.velocitySpread.y,
            preset.baseVelocity.z + unitDist(rng) * preset.velocitySpread.z
        };
    
        // 3. 寿命・重力・サイズ・色を preset からコピーする
        p.lifeTime = preset.lifeTime;
        p.currentTime = 0.0f;
        p.gravity = preset.gravity;
        p.startScale = preset.startScale;
        p.endScale = preset.endScale;
        p.startColor = preset.startColor;
        p.endColor = preset.endColor;
        p.color = preset.startColor;
        p.usePresetCurve = true;
    
        newParticles.push_back(p);
    }
    
    pm->AddParticles(newParticles);
}
