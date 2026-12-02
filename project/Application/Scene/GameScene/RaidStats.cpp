#include "RaidStats.h"
#include "Baziru3_Engine/Framework/IO/JsonSafeLoader.h"
#include <algorithm>
#include <cmath>

using BaziruEngine::IO::JsonSafeLoader;

bool RaidStats::StageConfig::IsOnBridgeX(float x, float halfWidth) const {
  for (float bx : bridgeCenterXList) {
    if (std::abs(x - bx) <= halfWidth) {
      return true;
    }
  }
  return false;
}

void RaidStats::Reset() {
  const bool keepAutoDemo = autoDemoMode;
  const int keepDemoCycle = autoDemoCycleIndex;
  const StageSelect keepStageSelect = State_StageSelect;
  const StageConfig keepStageConfig = stageConfig;
  *this = RaidStats{};
  stageConfig = keepStageConfig;
  autoDemoMode = keepAutoDemo;
  autoDemoCycleIndex = keepDemoCycle;
  State_StageSelect = keepStageSelect;
}

void RaidStats::LoadStageConfig() {
  stageConfig = StageConfig{}; // 一度リセット
  // ステージ切り替え
  if (State_StageSelect == StageSelect::MainRaid) {
    stageConfig.folder = "stages/stage2_wide";
  } else {
    stageConfig.folder = "stages/stage1_standard";
  }

  nlohmann::json configJson;
  bool loaded = JsonSafeLoader::LoadSafe(
      "Resources/" + stageConfig.folder + "/stage_config.json", configJson);

  // projetcが足りない可能性がある
  if (!loaded) {
    loaded = JsonSafeLoader::LoadSafe(
        "project/Resources/" + stageConfig.folder + "/stage_config.json",
        configJson);
  }
  if (loaded) {
    stageConfig.navCellSize = JsonSafeLoader::SafeGet<float>(
        configJson, "navCellSize", stageConfig.navCellSize);
    stageConfig.TutorialSigns = JsonSafeLoader::SafeGet<bool>(
        configJson, "showTutorialSigns", stageConfig.TutorialSigns);
  }

  // マップのサイズ抽出
  nlohmann::json layoutJson;
  bool layoutLoaded = JsonSafeLoader::LoadSafe(
      "Resources/" + stageConfig.folder + "/stage_layout.json", layoutJson);

  // projetcが足りない可能性がある
  if (!layoutLoaded) {
    layoutLoaded = JsonSafeLoader::LoadSafe(
        "project/Resources/" + stageConfig.folder + "/stage_layout.json",
        layoutJson);
  }

  // 最小最大・橋・脱出地点・物資木箱を stage_layout.json から自動抽出
  if (layoutLoaded && layoutJson.is_array()) {
    stageConfig.bridgeCenterXList.clear();
    stageConfig.lootCrates.clear();

    bool isFirst = true;
    for (const auto &obj : layoutJson) {
      if (!obj.contains("position") || !obj["position"].is_object()) {
        continue;
      }
      float x = JsonSafeLoader::SafeGet<float>(obj["position"], "x", 0.0f);
      float y = JsonSafeLoader::SafeGet<float>(obj["position"], "y", 0.0f);
      float z = JsonSafeLoader::SafeGet<float>(obj["position"], "z", 0.0f);
      if (isFirst || x < stageConfig.arenaMin.x)
        stageConfig.arenaMin.x = x;
      if (isFirst || x > stageConfig.arenaMax.x)
        stageConfig.arenaMax.x = x;
      if (isFirst || y < stageConfig.arenaMin.y)
        stageConfig.arenaMin.y = y;
      if (isFirst || y > stageConfig.arenaMax.y)
        stageConfig.arenaMax.y = y;
      if (isFirst || z < stageConfig.arenaMin.z)
        stageConfig.arenaMin.z = z;
      if (isFirst || z > stageConfig.arenaMax.z)
        stageConfig.arenaMax.z = z;
      isFirst = false;

      const std::string name =
          JsonSafeLoader::SafeGet<std::string>(obj, "name", "");
      const std::string type =
          JsonSafeLoader::SafeGet<std::string>(obj, "type", "");
      const std::string modelFile =
          JsonSafeLoader::SafeGet<std::string>(obj, "modelFilename", "");

      if (modelFile == "bridge.obj") {
        stageConfig.bridgeCenterXList.push_back(x);
      }
      if (type == "GoalRing" || name == "Goal_Extraction_Ring") {
        stageConfig.extractionPos = {x, y, z};
      }
      if (name.find("LootCrate") != std::string::npos) {
        stageConfig.lootCrates.push_back({name, {x, y, z}});
      }
    }

    if (stageConfig.bridgeCenterXList.empty()) {
      stageConfig.bridgeCenterXList = {-14.0f, 14.0f};
    } else {
      std::sort(stageConfig.bridgeCenterXList.begin(),
                stageConfig.bridgeCenterXList.end());
    }
  }
}

float RaidStats::GetAccuracy() const {
  return shotsFired > 0
             ? (static_cast<float>(shotsHit) / static_cast<float>(shotsFired)) *
                   kPercentMultiplier
             : 0.0f;
}

float RaidStats::GetRemainingTime() const {
  float rem = maxRaidTime - raidTime;
  return rem > 0.0f ? rem : 0.0f;
}
