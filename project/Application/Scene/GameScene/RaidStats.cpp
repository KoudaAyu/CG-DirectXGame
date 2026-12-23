#include "RaidStats.h"
#include "Baziru3_Engine/Framework/IO/JsonSafeLoader.h"
#include <algorithm>
#include <cmath>
#include <filesystem>

using BaziruEngine::IO::JsonSafeLoader;

bool RaidStats::StageConfig::IsOnBridgeX(float x, float halfWidth) const {
  for (float bx : bridgeCenterXList) {
    if (std::abs(x - bx) <= halfWidth) {
      return true;
    }
  }
  return false;
}

float RaidStats::StageConfig::GetRiverCenterZ(float x) const {
  if (TutorialSigns) {
    return 30.0f;
  }
  const float cx = (std::clamp)(x, -135.0f, 135.0f);
  return 38.0f - 11.0f * std::cos(cx / 30.0f) + 5.0f * std::sin(cx / 55.0f);
}

bool RaidStats::StageConfig::IsInRiver(float x, float z,
                                       float halfWidth) const {
  return std::abs(z - GetRiverCenterZ(x)) <= halfWidth;
}

bool RaidStats::StageConfig::IsInPond(float x, float z, float margin) const {
  for (const auto &p : ponds) {
    const float dx = x - p.position.x;
    const float dz = z - p.position.z;
    const float cs = std::cos(-p.rotY);
    const float sn = std::sin(-p.rotY);
    const float lx = dx * cs - dz * sn;
    const float lz = dx * sn + dz * cs;
    const float rx = (std::max)(1.0f, p.radiusX + margin);
    const float rz = (std::max)(1.0f, p.radiusZ + margin);
    if ((lx * lx) / (rx * rx) + (lz * lz) / (rz * rz) <= 1.0f) {
      return true;
    }
  }
  return false;
}

bool RaidStats::StageConfig::IsOnCreekBridge(float x, float z,
                                             float halfLen) const {
  const float rSq = halfLen * halfLen;
  for (const auto &br : riverBranches) {
    for (const auto &b : br.bridges) {
      const float dx = x - b.x;
      const float dz = z - b.z;
      if (dx * dx + dz * dz <= rSq) {
        return true;
      }
    }
  }
  return false;
}

bool RaidStats::StageConfig::IsInCreek(float x, float z, float margin,
                                       bool excludeBridges) const {
  if (excludeBridges && IsOnCreekBridge(x, z, 2.5f)) {
    return false;
  }
  for (const auto &br : riverBranches) {
    const float r = br.halfWidth + margin;
    const float rSq = r * r;
    for (size_t i = 0; i + 1 < br.points.size(); ++i) {
      const Vector3 &a = br.points[i];
      const Vector3 &b = br.points[i + 1];
      const float abx = b.x - a.x;
      const float abz = b.z - a.z;
      const float lenSq = abx * abx + abz * abz;
      float t = 0.0f;
      if (lenSq > 1e-4f) {
        t = (std::clamp)(((x - a.x) * abx + (z - a.z) * abz) / lenSq, 0.0f,
                         1.0f);
      }
      const float px = a.x + abx * t;
      const float pz = a.z + abz * t;
      const float dx = x - px;
      const float dz = z - pz;
      if (dx * dx + dz * dz <= rSq) {
        return true;
      }
    }
  }
  return false;
}

int RaidStats::StageConfig::FindActiveExtractionIndex(
    const Vector3 &playerPos, bool allTargetsDestroyed) const {
  for (int i = 0; i < (int)extractionPoints.size(); ++i) {
    const ExtractionPoint &ep = extractionPoints[i];
    if (!allTargetsDestroyed && ep.requiresAllTargets) {
      continue;
    }

    float dx = playerPos.x - ep.position.x;
    float dz = playerPos.z - ep.position.z;
    float distSq = dx * dx + dz * dz;

    if (distSq <= ep.radius * ep.radius) {
      return i;
    }
  }

  return -1;
}

Vector3 RaidStats::StageConfig::GetNearestExtractionPos(
    const Vector3 &playerPos) const {
  if (extractionPoints.empty()) {
    return extractionPos;
  }

  Vector3 nearsetPos = extractionPoints[0].position;
  float minDistSq = -1.0f;

  for (const ExtractionPoint &ep : extractionPoints) {
    float dx = playerPos.x - ep.position.x;
    float dz = playerPos.z - ep.position.z;
    float distSq = dx * dx + dz * dz;

    if (minDistSq < 0.0f || distSq < minDistSq) {
      minDistSq = distSq;
      nearsetPos = ep.position;
    }
  }

  return nearsetPos;
}

void RaidStats::Reset() {
  const bool keepAutoDemo = autoDemoMode;
  const int keepDemoCycle = autoDemoCycleIndex;
  const StageSelect keepStageSelect = State_StageSelect;
  const StageConfig keepStageConfig = stageConfig;
  const int keepBankRub = bankRub;
  const bool keepStashLoaded = stashLoaded;
  const bool keepBuyArmor = deployBuyArmor;
  const bool keepBuyMeds = deployBuyMeds;
  const bool keepBuyAmmo = deployBuyAmmo;
  bool keepUnlocked[kMaxForwardLZs];
  for (int i = 0; i < kMaxForwardLZs; ++i) {
    keepUnlocked[i] = unlockedForwardLZs[i];
  }
  const int keepSelectedLZ = selectedForwardLZ;
  uint8_t keepFog[kFogGridW * kFogGridH];
  for (int i = 0; i < kFogGridW * kFogGridH; ++i) {
    keepFog[i] = exploredFog[i];
  }
  *this = RaidStats{};
  stageConfig = keepStageConfig;
  autoDemoMode = keepAutoDemo;
  autoDemoCycleIndex = keepDemoCycle;
  State_StageSelect = keepStageSelect;
  bankRub = keepBankRub;
  stashLoaded = keepStashLoaded;
  deployBuyArmor = keepBuyArmor;
  deployBuyMeds = keepBuyMeds;
  deployBuyAmmo = keepBuyAmmo;
  for (int i = 0; i < kMaxForwardLZs; ++i) {
    unlockedForwardLZs[i] = keepUnlocked[i];
  }
  selectedForwardLZ = keepSelectedLZ;
  for (int i = 0; i < kFogGridW * kFogGridH; ++i) {
    exploredFog[i] = keepFog[i];
  }
}

int RaidStats::GetForwardDeployFee(int lzIdx) const {
  if (lzIdx < 0 || lzIdx >= kMaxForwardLZs) {
    return 0;
  }
  return kForwardDeployFees[lzIdx];
}

bool RaidStats::IsForwardLZUnlocked(int lzIdx) const {
  if (lzIdx < 0 || lzIdx >= kMaxForwardLZs) {
    return true; // -1 (南側初期地点) は常時解放
  }
  return unlockedForwardLZs[lzIdx];
}

bool RaidStats::CanDeployAtForwardLZ(int lzIdx) const {
  if (lzIdx < 0) {
    return true;
  }
  if (lzIdx >= kMaxForwardLZs) {
    return false;
  }
  return unlockedForwardLZs[lzIdx];
}

void RaidStats::UnlockForwardLZ(int lzIdx) {
  if (lzIdx < 0 || lzIdx >= kMaxForwardLZs) {
    return;
  }
  lastExtractedLZIndex = lzIdx;
  if (!unlockedForwardLZs[lzIdx]) {
    unlockedForwardLZs[lzIdx] = true;
    newlyUnlockedForwardLZ = true;
  }
  selectedForwardLZ = lzIdx;
}

int RaidStats::ConsumeSelectedDeployFee() {
  lastDeployFeePaid = 0;
  if (!IsFreeExtractionStage() || selectedForwardLZ < 0) {
    return 0;
  }
  if (!CanDeployAtForwardLZ(selectedForwardLZ)) {
    selectedForwardLZ = -1;
    return 0;
  }
  const int fee = GetForwardDeployFee(selectedForwardLZ);
  bankRub = (std::max)(0, bankRub - fee);
  lastDeployFeePaid = fee;
  return fee;
}

void RaidStats::CycleSelectedForwardLZ() {
  // 順番: 初期(-1) -> 中央中継(3) -> 東港(1) -> 西レーダー(2) -> 北司令部(0)
  constexpr int kOrder[5] = {-1, 3, 1, 2, 0};
  int curPos = 0;
  for (int i = 0; i < 5; ++i) {
    if (kOrder[i] == selectedForwardLZ) {
      curPos = i;
      break;
    }
  }
  for (int step = 1; step <= 5; ++step) {
    const int cand = kOrder[(curPos + step) % 5];
    if (CanDeployAtForwardLZ(cand)) {
      selectedForwardLZ = cand;
      return;
    }
  }
  selectedForwardLZ = -1;
}

const char *RaidStats::GetForwardDeployLabel(int lzIdx) const {
  switch (lzIdx) {
  case 0:
    return reinterpret_cast<const char *>(u8"北部司令部LZ");
  case 1:
    return reinterpret_cast<const char *>(u8"東港ドックLZ");
  case 2:
    return reinterpret_cast<const char *>(u8"西レーダーLZ");
  case 3:
    return reinterpret_cast<const char *>(u8"中央中継LZ");
  default:
    return reinterpret_cast<const char *>(u8"南側初期地点");
  }
}

Vector3 RaidStats::GetStage2SpawnPosition() const {
  if (!IsFreeExtractionStage() || selectedForwardLZ < 0 ||
      selectedForwardLZ >= kMaxForwardLZs) {
    return {0.0f, 0.0f, 0.0f};
  }
  // 各LZパッド(半径3.2m)のすぐ外側5.5mの安全・障害物クリア地点へ降下
  switch (selectedForwardLZ) {
  case 0:
    return {0.0f, 0.0f, 206.5f};   // 北部司令部LZの南側5.5m
  case 1:
    return {84.0f, 0.0f, -1.5f};   // 東港ドックLZの南側5.5m
  case 2:
    return {-84.5f, 0.0f, 118.0f}; // 西レーダーLZの東側5.5m
  case 3:
    return {0.0f, 0.0f, 48.5f};    // 中央中継LZの南側5.5m（検問ゲート直前）
  default:
    return {0.0f, 0.0f, 0.0f};
  }
}

void RaidStats::RevealFogAround(float wx, float wz, float radius) {
  const float cellW = (kFogMaxX - kFogMinX) / static_cast<float>(kFogGridW);
  const float cellH = (kFogMaxZ - kFogMinZ) / static_cast<float>(kFogGridH);
  const int minGx = (std::max)(
      0, static_cast<int>(std::floor((wx - radius - kFogMinX) / cellW)));
  const int maxGx = (std::min)(
      kFogGridW - 1,
      static_cast<int>(std::floor((wx + radius - kFogMinX) / cellW)));
  const int minGz = (std::max)(
      0, static_cast<int>(std::floor((wz - radius - kFogMinZ) / cellH)));
  const int maxGz = (std::min)(
      kFogGridH - 1,
      static_cast<int>(std::floor((wz + radius - kFogMinZ) / cellH)));
  const float rSq = radius * radius;
  for (int gz = minGz; gz <= maxGz; ++gz) {
    const float cz = kFogMinZ + (static_cast<float>(gz) + 0.5f) * cellH;
    const float dz = cz - wz;
    for (int gx = minGx; gx <= maxGx; ++gx) {
      const float cx = kFogMinX + (static_cast<float>(gx) + 0.5f) * cellW;
      const float dx = cx - wx;
      if (dx * dx + dz * dz <= rSq) {
        exploredFog[gz * kFogGridW + gx] = 1u;
      }
    }
  }
}

bool RaidStats::IsFogCellExplored(int gx, int gz) const {
  if (gx < 0 || gx >= kFogGridW || gz < 0 || gz >= kFogGridH) {
    return false;
  }
  return exploredFog[gz * kFogGridW + gx] != 0u;
}

bool RaidStats::IsFogExplored(float wx, float wz) const {
  const float cellW = (kFogMaxX - kFogMinX) / static_cast<float>(kFogGridW);
  const float cellH = (kFogMaxZ - kFogMinZ) / static_cast<float>(kFogGridH);
  const int gx = static_cast<int>(std::floor((wx - kFogMinX) / cellW));
  const int gz = static_cast<int>(std::floor((wz - kFogMinZ) / cellH));
  return IsFogCellExplored(gx, gz);
}

int RaidStats::GetFogExploredPercent() const {
  int count = 0;
  constexpr int kTotal = kFogGridW * kFogGridH;
  for (int i = 0; i < kTotal; ++i) {
    if (exploredFog[i] != 0u) {
      ++count;
    }
  }
  return (count * 100) / kTotal;
}

void RaidStats::LoadStash() {
  if (stashLoaded) {
    return;
  }
  stashLoaded = true;

  // 初期降下地点(0,0)周辺だけは最初から解放しておく
  RevealFogAround(0.0f, 0.0f, 26.0f);

  nlohmann::json stashJson;
  bool loaded =
      JsonSafeLoader::LoadSafe("Resources/player_stash.json", stashJson);
  if (!loaded) {
    loaded = JsonSafeLoader::LoadSafe("project/Resources/player_stash.json",
                                      stashJson);
  }
  if (loaded) {
    bankRub = JsonSafeLoader::SafeGet<int>(stashJson, "bankRub", bankRub);
    if (stashJson.contains("unlockedForwardLZs") &&
        stashJson["unlockedForwardLZs"].is_array()) {
      const auto &arr = stashJson["unlockedForwardLZs"];
      for (int i = 0; i < kMaxForwardLZs && i < static_cast<int>(arr.size());
           ++i) {
        if (arr[i].is_boolean()) {
          unlockedForwardLZs[i] = arr[i].get<bool>();
        }
      }
    }
    selectedForwardLZ = JsonSafeLoader::SafeGet<int>(
        stashJson, "selectedForwardLZ", selectedForwardLZ);
    if (selectedForwardLZ >= kMaxForwardLZs ||
        (selectedForwardLZ >= 0 && !unlockedForwardLZs[selectedForwardLZ])) {
      selectedForwardLZ = -1;
    }
    if (stashJson.contains("exploredFog") &&
        stashJson["exploredFog"].is_string()) {
      const std::string fogStr = stashJson["exploredFog"].get<std::string>();
      constexpr int kTotal = kFogGridW * kFogGridH;
      const int n = (std::min)(kTotal, static_cast<int>(fogStr.size()));
      for (int i = 0; i < n; ++i) {
        if (fogStr[i] == '1') {
          exploredFog[i] = 1u;
        }
      }
    }
  }
  // 解放済みヘリポート周囲も霧を晴らしておく
  constexpr Vector3 kLzPos[kMaxForwardLZs] = {
      {0.0f, 0.0f, 212.0f},
      {84.0f, 0.0f, 4.0f},
      {-90.0f, 0.0f, 118.0f},
      {0.0f, 0.0f, 54.0f},
  };
  for (int i = 0; i < kMaxForwardLZs; ++i) {
    if (unlockedForwardLZs[i]) {
      RevealFogAround(kLzPos[i].x, kLzPos[i].z, 22.0f);
    }
  }
}

void RaidStats::SaveStash() const {
  nlohmann::json stashJson = nlohmann::json::object();
  stashJson["bankRub"] = bankRub;
  nlohmann::json lzArr = nlohmann::json::array();
  for (int i = 0; i < kMaxForwardLZs; ++i) {
    lzArr.push_back(unlockedForwardLZs[i]);
  }
  stashJson["unlockedForwardLZs"] = lzArr;
  stashJson["selectedForwardLZ"] = selectedForwardLZ;

  constexpr int kTotal = kFogGridW * kFogGridH;
  std::string fogStr(kTotal, '0');
  for (int i = 0; i < kTotal; ++i) {
    if (exploredFog[i] != 0u) {
      fogStr[i] = '1';
    }
  }
  stashJson["exploredFog"] = fogStr;

  const std::string path = std::filesystem::exists("Resources")
                               ? "Resources/player_stash.json"
                               : "project/Resources/player_stash.json";
  JsonSafeLoader::SaveSafe(path, stashJson);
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

    stageConfig.extractionPoints.clear();
    if (configJson.contains("extractionPoints") &&
        configJson["extractionPoints"].is_array()) {
      for (const auto &epJson : configJson["extractionPoints"]) {
        if (!epJson.is_object()) {
          continue;
        }
        ExtractionPoint ep{};
        ep.name = JsonSafeLoader::SafeGet<std::string>(epJson, "name", ep.name);
        ep.position.x = JsonSafeLoader::SafeGet<float>(epJson, "x", 0.0f);
        ep.position.y = JsonSafeLoader::SafeGet<float>(epJson, "y", 0.01f);
        ep.position.z = JsonSafeLoader::SafeGet<float>(epJson, "z", 0.0f);
        ep.radius = JsonSafeLoader::SafeGet<float>(epJson, "radius", ep.radius);
        ep.requiresAllTargets = JsonSafeLoader::SafeGet<bool>(
            epJson, "requiresAllTargets", ep.requiresAllTargets);
        stageConfig.extractionPoints.push_back(ep);
      }
    }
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

  // 最小最大・橋・脱出地点・物資木箱・池・丘を stage_layout.json から自動抽出
  if (layoutLoaded && layoutJson.is_array()) {
    stageConfig.bridgeCenterXList.clear();
    stageConfig.lootCrates.clear();
    stageConfig.ponds.clear();
    stageConfig.hills.clear();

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

      if (modelFile == "bridge.obj" &&
          name.find("CreekBridge") == std::string::npos) {
        stageConfig.bridgeCenterXList.push_back(x);
      }
      if (type == "GoalRing" || name == "Goal_Extraction_Ring") {
        stageConfig.extractionPos = {x, y, z};
      }
      if (name.find("LootCrate") != std::string::npos) {
        stageConfig.lootCrates.push_back({name, {x, y, z}});
      }
      if (modelFile.find("pond_water") != std::string::npos) {
        float sx = 1.0f, sz = 1.0f, ry = 0.0f;
        if (obj.contains("scale") && obj["scale"].is_object()) {
          sx = JsonSafeLoader::SafeGet<float>(obj["scale"], "x", 1.0f);
          sz = JsonSafeLoader::SafeGet<float>(obj["scale"], "z", 1.0f);
        }
        if (obj.contains("rotation") && obj["rotation"].is_object()) {
          ry = JsonSafeLoader::SafeGet<float>(obj["rotation"], "y", 0.0f);
        }
        stageConfig.ponds.push_back({{x, y, z}, sx * 10.5f, sz * 8.0f, ry});
      }
      if (modelFile.find("hill_rock") != std::string::npos) {
        float sx = 1.0f, sz = 1.0f, ry = 0.0f;
        if (obj.contains("scale") && obj["scale"].is_object()) {
          sx = JsonSafeLoader::SafeGet<float>(obj["scale"], "x", 1.0f);
          sz = JsonSafeLoader::SafeGet<float>(obj["scale"], "z", 1.0f);
        }
        if (obj.contains("rotation") && obj["rotation"].is_object()) {
          ry = JsonSafeLoader::SafeGet<float>(obj["rotation"], "y", 0.0f);
        }
        stageConfig.hills.push_back({{x, y, z}, sx * 6.8f, sz * 5.2f, ry});
      }
    }

    if (stageConfig.bridgeCenterXList.empty()) {
      stageConfig.bridgeCenterXList = {-14.0f, 14.0f};
    } else {
      std::sort(stageConfig.bridgeCenterXList.begin(),
                stageConfig.bridgeCenterXList.end());
    }
  }

  // stage_config.json に extractionPoints が無い場合は GoalRing 1か所を自動登録（Stage 1 互換）
  if (stageConfig.extractionPoints.empty()) {
    ExtractionPoint fallback{};
    fallback.name = "HELIPAD LZ";
    fallback.position = stageConfig.extractionPos;
    fallback.radius = 2.2f;
    fallback.requiresAllTargets = stageConfig.TutorialSigns;
    stageConfig.extractionPoints.push_back(fallback);
  } else {
    stageConfig.extractionPos = stageConfig.extractionPoints[0].position;
  }

  // Stage 2：森林の池と本流をつなぐ自然な分岐支流（西支流・東支流・北東渓流）
  stageConfig.riverBranches.clear();
  if (!stageConfig.TutorialSigns) {
    // 1. 西支流：西の池(-38,118)から南下し本流北岸(-35.5,33.4)へ合流（途中に木橋2本）
    RiverBranch westBranch{};
    westBranch.halfWidth = 1.85f;
    westBranch.points = {
        {-38.0f, 0.0f, 111.0f}, {-33.0f, 0.0f, 99.0f},
        {-29.5f, 0.0f, 84.0f},  {-34.5f, 0.0f, 68.0f},
        {-38.0f, 0.0f, 52.0f},  {-35.5f, 0.0f, 33.4f},
    };
    westBranch.bridges = {
        {-30.2f, 0.0f, 84.0f},
        {-37.2f, 0.0f, 54.0f},
    };
    stageConfig.riverBranches.push_back(westBranch);

    // 2. 東支流：東の池(50,76)から本流北岸(56.0,48.0)へ合流（途中に木橋1本）
    RiverBranch eastBranch{};
    eastBranch.halfWidth = 1.80f;
    eastBranch.points = {
        {52.0f, 0.0f, 70.0f},
        {57.5f, 0.0f, 58.0f},
        {56.0f, 0.0f, 48.0f},
    };
    eastBranch.bridges = {
        {57.0f, 0.0f, 58.0f},
    };
    stageConfig.riverBranches.push_back(eastBranch);

    // 3. 北東渓流：北東の丘陵(64,116)から東の池(50,82)へ流れ込む渓流（木橋1本）
    RiverBranch neStream{};
    neStream.halfWidth = 1.65f;
    neStream.points = {
        {62.0f, 0.0f, 114.0f},
        {54.0f, 0.0f, 100.0f},
        {51.0f, 0.0f, 82.0f},
    };
    neStream.bridges = {
        {54.5f, 0.0f, 99.0f},
    };
    stageConfig.riverBranches.push_back(neStream);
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
