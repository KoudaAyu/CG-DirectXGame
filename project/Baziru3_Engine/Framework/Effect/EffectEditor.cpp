#include "EffectEditor.h"
#include "ParticleManager.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <nlohmann/json.hpp>
#include <random>

#ifdef USE_IMGUI
#include <imgui.h>
#include "EditorLayout.h"
#endif

// Vector3 / Vector4 を自動で JSON に変換・復元するルール
// これを用意しておくと、float でも Vector3 でも Vector4 でも全部「jp["名前"] = 変数;」の1行で書ける！
inline void to_json(nlohmann::json& j, const Vector3& v) { j = { v.x, v.y, v.z }; }
inline void from_json(const nlohmann::json& j, Vector3& v)
{
    if (j.is_array() && j.size() == 3) v = { j[0].get<float>(), j[1].get<float>(), j[2].get<float>() };
}
inline void to_json(nlohmann::json& j, const Vector4& v) { j = { v.x, v.y, v.z, v.w }; }
inline void from_json(const nlohmann::json& j, Vector4& v)
{
    if (j.is_array() && j.size() == 4) v = { j[0].get<float>(), j[1].get<float>(), j[2].get<float>(), j[3].get<float>() };
}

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
    // =========================================================================
    // 【左パネル: Hierarchy】既存の「Hierarchy (一覧)」の下に Effects 欄を合流！
    // =========================================================================
    if (EditorState::showHierarchy)
    {
        EditorState::PrepareHierarchyWindow();
        ImGui::Begin("Hierarchy (一覧)", &EditorState::showHierarchy);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.35f, 1.0f), "Effects (エフェクト)");

        // --- エフェクト追加・複製・削除ボタン ---
        if (ImGui::SmallButton("+ 追加"))
        {
            EffectPreset newPreset{};
            newPreset.name = "Effect_" + std::to_string(presets_.size());

            presets_.push_back(newPreset);
            selectedPresetIndex_ = static_cast<int>(presets_.size()) - 1;
            EditorState::selectedTarget = EditorTarget::Effect;
        }

        ImGui::SameLine();
        if (ImGui::SmallButton("複製"))
        {
            if (!presets_.empty() && selectedPresetIndex_ >= 0 && selectedPresetIndex_ < static_cast<int>(presets_.size()))
            {
                EffectPreset Effect_copy = presets_[selectedPresetIndex_];
                Effect_copy.name = "Copy_" + std::to_string(presets_.size());

                presets_.push_back(Effect_copy);
                selectedPresetIndex_ = static_cast<int>(presets_.size()) - 1;
                EditorState::selectedTarget = EditorTarget::Effect;
            }
        }

        ImGui::SameLine();
        if (ImGui::SmallButton("削除"))
        {
            // 最低1個は残すため、2個以上あるときだけ削除できるようにする
            if (presets_.size() > 1 && selectedPresetIndex_ >= 0 && selectedPresetIndex_ < static_cast<int>(presets_.size()))
            {
                presets_.erase(presets_.begin() + selectedPresetIndex_);

                // 末尾の際に範囲外にならないように補正
                if (selectedPresetIndex_ >= static_cast<int>(presets_.size()))
                {
                    selectedPresetIndex_ = static_cast<int>(presets_.size()) - 1;
                }
            }
        }

        // --- エフェクト一覧リスト（クリックで右の Inspector がエフェクト設定に切り替わる！） ---
        for (int i = 0; i < static_cast<int>(presets_.size()); ++i)
        {
            std::string checkId = "##enable_" + std::to_string(i);
            ImGui::Checkbox(checkId.c_str(), &presets_[i].enabled);
            ImGui::SameLine();

            const bool isSelected = (EditorState::selectedTarget == EditorTarget::Effect && selectedPresetIndex_ == i);
            if (ImGui::Selectable(presets_[i].name.c_str(), isSelected))
            {
                selectedPresetIndex_ = i;
                EditorState::selectedTarget = EditorTarget::Effect;
            }
        }

        ImGui::End();
    }

    // =========================================================================
    // 【右パネル: Inspector】左で「エフェクト」を選んだときだけ詳細スライダーを表示！
    // =========================================================================
    if (EditorState::showInspector)
    {
        EditorState::PrepareInspectorWindow();
        ImGui::Begin("Inspector (詳細設定)", &EditorState::showInspector);
        ImGui::PushItemWidth(128.0f);

        if (EditorState::selectedTarget == EditorTarget::Effect && !presets_.empty() && selectedPresetIndex_ >= 0 && selectedPresetIndex_ < static_cast<int>(presets_.size()))
        {
            EffectPreset& cur = presets_[selectedPresetIndex_];

            ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.35f, 1.0f), "[選択中] Effect: %s", cur.name.c_str());

            // JSON 保存・読込ボタン
            if (ImGui::Button("JSON保存"))
            {
                SaveToFile();
            }
            ImGui::SameLine();
            if (ImGui::Button("JSON読込"))
            {
                LoadFromFile();
            }
            if (!statusMessage_.empty())
            {
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(0.4f, 0.95f, 0.6f, 1.0f), "%s", statusMessage_.c_str());
            }

            ImGui::Separator();

            if (ImGui::Button("1回再生"))
            {
                EmitPreset(cur, previewPosition_);
            }
            ImGui::SameLine();
            ImGui::Checkbox("自動ループ", &autoLoop_);
            ImGui::SliderFloat("再生間隔 (秒)", &loopInterval_, 0.1f, 3.0f, "%.2f");
            ImGui::DragFloat3("発生位置", &previewPosition_.x, 0.1f);

            ImGui::Separator();

            // エディタ上でエフェクト名を自由に変更できる入力欄
            char nameBuf[64]{};
            strncpy_s(nameBuf, sizeof(nameBuf), cur.name.c_str(), _TRUNCATE);
            if (ImGui::InputText("エフェクト名", nameBuf, sizeof(nameBuf)))
            {
                cur.name = nameBuf;
            }

            ImGui::Checkbox("このエフェクトを表示", &cur.enabled);
            ImGui::SliderInt("1回の発生数", &cur.emitCount, 1, 100);
            ImGui::SliderFloat("寿命 (秒)", &cur.lifeTime, 0.1f, 5.0f, "%.2f");
            ImGui::SliderFloat("発生範囲の広さ", &cur.spawnRadius, 0.0f, 5.0f, "%.2f");
            EditorState::HelpTooltip("粒がランダムに散らばって出現する半径");

            ImGui::DragFloat3("基本の速度", &cur.baseVelocity.x, 0.1f);
            ImGui::DragFloat3("速度のばらつき", &cur.velocitySpread.x, 0.1f);
            ImGui::SliderFloat("重力", &cur.gravity, -10.0f, 20.0f, "%.2f");
            EditorState::HelpTooltip("プラスで下へ落ち、マイナスで上へ昇ります");

            ImGui::SliderFloat("開始サイズ", &cur.startScale, 0.01f, 3.0f, "%.2f");
            ImGui::SliderFloat("終了サイズ", &cur.endScale, 0.01f, 3.0f, "%.2f");

            // TODO: 合成モード (0:通常, 1:加算, 2:減算, 3:乗算, 4:スクリーン) を選ぶ UI を追加 (ImGui::Combo)

            ImGui::ColorEdit4("開始の色", &cur.startColor.x);
            ImGui::ColorEdit4("終了の色", &cur.endColor.x);
        }

        ImGui::PopItemWidth();
        ImGui::End();
    }
#endif
}

bool EffectEditor::SaveToFile(const std::string& filePath) const
{
    nlohmann::json root;
    root["previewPosition"] = previewPosition_;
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
        jp["baseVelocity"] = p.baseVelocity;
        jp["velocitySpread"] = p.velocitySpread;

        // =========================================================================
        // TODO [Lv.3 - 3]: 上の変換ルール (to_json) を追加したので、
        //                  float も Vector3 も Vector4 も全部「jp["キー"] = p.変数;」で書けるようになったよ！
        //                  下の startScale / endScale / startColor / endColor の4行を
        //                  全部シンプルな「jp["..."] = p....;」に書き換えてみよう！
        // =========================================================================
        jp["gravity"] = p.gravity;
        jp["startScale"] = p.startScale;
        jp["endScale"] = p.endScale;

        jp["startColor"] = p.startColor;
        jp["endColor"] = p.endColor;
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

        previewPosition_ = root.value("previewPosition", previewPosition_);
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
                p.baseVelocity = jp.value("baseVelocity", p.baseVelocity);
                p.velocitySpread = jp.value("velocitySpread", p.velocitySpread);
                p.gravity = jp.value("gravity", p.gravity);
                p.startScale = jp.value("startScale", p.startScale);
                p.endScale = jp.value("endScale", p.endScale);
                p.startColor = jp.value("startColor", p.startColor);
                p.endColor = jp.value("endColor", p.endColor);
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
        // TODO: プリセットの合成モードをパーティクルに反映する
    
        newParticles.push_back(p);
    }
    
    pm->AddParticles(newParticles);
}
