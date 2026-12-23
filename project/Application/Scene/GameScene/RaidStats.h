#pragma once
#include "Vector.h"
#include <string>
#include <vector>

enum StageSelect {
  Tutorial,
  MainRaid,
};

/// <summary>
/// レイド戦績データ管理シングルトン
/// 出撃から脱出/死亡までの戦績（時間、撃破数、命中率、獲得物資など）を保持し、
/// クリア画面・ゲームオーバー画面へリアルタイムに伝達します。
/// </summary>
struct RaidStats {
  static constexpr float kDefaultMaxRaidTime = 300.0f; // 5分 (300秒)
  static constexpr int kDefaultTotalTargets = 3;
  static constexpr float kDefaultMaxHp = 100.0f;
  static constexpr float kPercentMultiplier = 100.0f;
  static constexpr const char *kDefaultCauseOfDeath =
      "HOSTILE GUNFIRE (7.62x39mm PS)";
  static constexpr const char *kDefaultKillerName = "HOSTILE PATROL";

  static RaidStats &GetInstance() {
    static RaidStats instance;
    return instance;
  }

  struct StageLootCrate {
    std::string name;
    Vector3 position = {0.0f, 0.0f, 0.0f};
  };

  struct ExtractionPoint {
    std::string name = "HELIPAD LZ";
    Vector3 position = {15.5f, 0.018f, 59.5f};
    float radius = 3.0f;
    bool requiresAllTargets = true;
  };

  struct TerrainFeature {
    Vector3 position = {0.0f, 0.0f, 0.0f};
    float radiusX = 8.0f;
    float radiusZ = 6.0f;
    float rotY = 0.0f;
  };

  struct RiverBranch {
    std::vector<Vector3> points;
    float halfWidth = 1.85f;
    std::vector<Vector3> bridges;
  };

  struct StageConfig {
    std::string folder = "stages/stage1_standard";
    Vector3 arenaMin = {-32.5f, 0.0f, -10.5f};
    Vector3 arenaMax = {32.5f, 0.0f, 67.5f};
    float navCellSize = 1.0f;
    bool TutorialSigns = true;
    Vector3 extractionPos = {15.5f, 0.018f, 59.5f};
    std::vector<float> bridgeCenterXList = {-14.0f, 14.0f};
    std::vector<StageLootCrate> lootCrates;

    std::vector<ExtractionPoint> extractionPoints;
    std::vector<TerrainFeature> ponds;
    std::vector<TerrainFeature> hills;
    std::vector<RiverBranch> riverBranches;

    bool IsOnBridgeX(float x, float halfWidth) const;
    float GetRiverCenterZ(float x) const;
    bool IsInRiver(float x, float z, float halfWidth = 2.35f) const;
    bool IsInPond(float x, float z, float margin = 0.0f) const;
    bool IsInCreek(float x, float z, float margin = 0.0f,
                   bool excludeBridges = true) const;
    bool IsOnCreekBridge(float x, float z, float halfLen = 2.6f) const;
    int FindActiveExtractionIndex(const Vector3 &playerPos,
                                  bool allTargetsDestroyed) const;
    Vector3 GetNearestExtractionPos(const Vector3 &playerPos) const;
  };

  StageConfig stageConfig;
  void LoadStageConfig();

  void Reset();

  void LoadStash();
  void SaveStash() const;
  bool IsFreeExtractionStage() const {
    return State_StageSelect == StageSelect::MainRaid;
  }

  // Stage 2 (MainRaid) ヘリポート解放 ＆ 出撃地点選択システム（手数料なし・到達で即解放）
  static constexpr int kMaxForwardLZs = 4;
  // stage2_wide/stage_config.json の extractionPoints 順:
  // 0: NORTH HELIPAD, 1: EAST PORT, 2: WEST RADAR, 3: CENTRAL RELAY
  static constexpr int kForwardDeployFees[kMaxForwardLZs] = {0, 0, 0, 0};
  bool unlockedForwardLZs[kMaxForwardLZs] = {false, false, false, false};
  int selectedForwardLZ = -1; // -1 = 南側初期降下 (無料) / 0..2 = 解放済み中継LZ
  int lastExtractedLZIndex = -1;
  bool newlyUnlockedForwardLZ = false;
  int lastDeployFeePaid = 0;

  int GetForwardDeployFee(int lzIdx) const;
  bool IsForwardLZUnlocked(int lzIdx) const;
  bool CanDeployAtForwardLZ(int lzIdx) const;
  void UnlockForwardLZ(int lzIdx);
  int ConsumeSelectedDeployFee();
  void CycleSelectedForwardLZ();
  const char *GetForwardDeployLabel(int lzIdx) const;
  Vector3 GetStage2SpawnPosition() const;

  // Stage 2 (MainRaid) Fog of War（歩いた範囲だけマップが解放される探索グリッド・永続保存）
  static constexpr int kFogGridW = 32;
  static constexpr int kFogGridH = 32;
  static constexpr float kFogMinX = -135.0f;
  static constexpr float kFogMaxX = 135.0f;
  static constexpr float kFogMinZ = -42.0f;
  static constexpr float kFogMaxZ = 238.0f;
  uint8_t exploredFog[kFogGridW * kFogGridH]{};

  void RevealFogAround(float wx, float wz, float radius = 26.0f);
  bool IsFogCellExplored(int gx, int gz) const;
  bool IsFogExplored(float wx, float wz) const;
  int GetFogExploredPercent() const;

  bool autoDemoMode =
      false; // 起動時から自動デモON（[F7]で自動デモ⇔手動操作をいつでも切替）
  int autoDemoCycleIndex =
      0; // 0: 1周目(即死→GameOver救難演出) / 1: 2周目(全制圧→Clear脱出演出)
  StageSelect State_StageSelect = StageSelect::Tutorial;
  float raidTime = 0.0f;
  int bankRub = 10000; // 累計持金額
  bool stashLoaded = false;
  int fieldSupplySpentRub = 0; // 補給物資の合計金額

  // 出撃前スタッシュ装備支給トグル（所持金RUBを消費して次レイドへ持ち込み）
  static constexpr int kLoadoutArmorCost = 5000;
  static constexpr int kLoadoutMedsCost  = 4000;
  static constexpr int kLoadoutAmmoCost  = 3000;
  bool deployBuyArmor = false;
  bool deployBuyMeds  = false;
  bool deployBuyAmmo  = false;
  int GetPendingLoadoutCost() const {
    return (deployBuyArmor ? kLoadoutArmorCost : 0) +
           (deployBuyMeds  ? kLoadoutMedsCost  : 0) +
           (deployBuyAmmo  ? kLoadoutAmmoCost  : 0);
  }
  float maxRaidTime = kDefaultMaxRaidTime;
  int enemiesKilled = 0;
  int targetsDestroyed = 0;
  int totalTargets = kDefaultTotalTargets;
  int shotsFired = 0;
  int shotsHit = 0;
  int totalLootValue = 0;
  int medkitsUsed = 0;
  float remainingHp = kDefaultMaxHp;
  float maxHp = kDefaultMaxHp;
  int damageTakenCount = 0;
  int lootedGoldDucks = 0;
  int lootedCashCount = 0;
  int lootedCashValue = 0;
  int lootedMedkits = 0;
  int lootedAmmoBoxes = 0;
  bool isSurvived = false;
  bool isMIA = false;
  std::string causeOfDeath = kDefaultCauseOfDeath;
  std::string killerName = kDefaultKillerName;

  float GetAccuracy() const;
  float GetRemainingTime() const;
};
