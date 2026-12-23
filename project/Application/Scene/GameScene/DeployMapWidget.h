#pragma once
#include "Application/Audio/TacticalAudio.h"
#include "Application/UI/TacticalUICanvas.h"
#include "RaidStats.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

/// <summary>
/// Stage 2 (MainRaid) 用のインタラクティブなタクティカル降下マップウィジェット
/// タイトル／クリア／ゲームオーバー各画面で共通表示し、初期地点と4か所のヘリポートの位置を
/// 視覚的に確認しながらマップ上のピンを直接クリックして出撃地点を選べます。
/// </summary>
namespace DeployMapWidget {

inline float Stage2RiverCenterZ(float x) {
  const float cx = (std::clamp)(x, -135.0f, 135.0f);
  return 38.0f - 11.0f * std::cos(cx / 30.0f) + 5.0f * std::sin(cx / 55.0f);
}

inline uint32_t ScaleAlpha(uint32_t col, float alphaMul) {
  const float a = static_cast<float>((col >> 24) & 0xFFu) *
                  (std::clamp)(alphaMul, 0.0f, 1.0f);
  return (col & 0x00FFFFFFu) | (static_cast<uint32_t>(a) << 24);
}

/// <summary>
/// 降下地点選択マップを描画し、解放済みピンがクリックされた場合は selectedForwardLZ を更新して true を返す
/// </summary>
inline bool DrawAndHandleInput(TacticalDrawList *dl, TacticalUICanvas *ui,
                               float x0, float y0, float w, float h,
                               float uiScale, float alpha, bool allowClick,
                               bool *outClickedMapArea = nullptr,
                               int externalInspectIdx = -99,
                               int *outHoveredPinIdx = nullptr) {
  if (!dl || !ui || alpha <= 0.02f) {
    return false;
  }

  auto &stats = RaidStats::GetInstance();
  stats.LoadStash();
  const TacticalFont *fontSub = ui->GetFont(UIFontRole::SubBoldJP);
  const TacticalFont *fontBody = ui->GetFont(UIFontRole::DefaultJP);
  const float timeNow = static_cast<float>(ui->GetTime());
  const float pulse = 0.5f + 0.5f * std::sin(timeNow * 5.0f);

  const float x1 = x0 + w;
  const float y1 = y0 + h;
  // 小サイズ(180px)〜大モーダル(460px)まで自動で美しくスケール
  const float mScale = uiScale * (std::clamp)((h / (std::max)(uiScale, 0.25f)) / 220.0f, 0.85f, 1.85f);

  // 外枠パネル（ミリタリー・マットチャコール＋ブラスオリーブ縁）
  dl->AddRectFilled(UIVec2(x0, y0), UIVec2(x1, y1),
                    ScaleAlpha(UI_COL32(22, 24, 21, 242), alpha),
                    3.0f * uiScale);
  dl->AddRect(UIVec2(x0, y0), UIVec2(x1, y1),
              ScaleAlpha(UI_COL32(114, 114, 102, 210), alpha), 3.0f * uiScale,
              UIDrawFlags_None, 1.2f * uiScale);

  // ヘッダー帯
  const float hdrH = 22.0f * mScale;
  dl->AddRectFilled(UIVec2(x0, y0), UIVec2(x1, y0 + hdrH),
                    ScaleAlpha(UI_COL32(31, 33, 28, 245), alpha),
                    2.0f * uiScale);
  char hdrBuf[96];
  std::snprintf(hdrBuf, sizeof(hdrBuf), "%s   %s %d%%",
                reinterpret_cast<const char *>(u8"作戦地図"),
                reinterpret_cast<const char *>(u8"踏破"),
                stats.GetFogExploredPercent());
  dl->AddText(fontSub, 11.2f * mScale,
              UIVec2(x0 + 8.0f * mScale, y0 + 4.2f * mScale),
              ScaleAlpha(UI_COL32(232, 226, 212, 245), alpha), hdrBuf);

  // マップ内座標変換: X[-135..+135], Z[-42..+238] (上が北=+Z)
  const float pad = 7.0f * mScale;
  const float mx0 = x0 + pad;
  const float my0 = y0 + hdrH + 4.0f * mScale;
  const float mw = w - pad * 2.0f;
  const float mh = h - hdrH - pad - 4.0f * mScale;
  constexpr float kMinX = -135.0f, kMaxX = 135.0f;
  constexpr float kMinZ = -42.0f, kMaxZ = 238.0f;

  auto toPx = [&](float wx, float wz) -> UIVec2 {
    const float u = (wx - kMinX) / (kMaxX - kMinX);
    const float v = 1.0f - (wz - kMinZ) / (kMaxZ - kMinZ);
    return UIVec2(mx0 + u * mw, my0 + v * mh);
  };

  // 開示済みエリア用の地形ベース（落ち着いたオリーブ系前哨／渋い赤茶系深部）
  const UIVec2 secSplitL = toPx(kMinX, 74.0f);
  dl->AddRectFilled(UIVec2(mx0, my0), UIVec2(mx0 + mw, secSplitL.y),
                    ScaleAlpha(UI_COL32(58, 40, 36, 238), alpha),
                    1.0f * uiScale);
  dl->AddRectFilled(UIVec2(mx0, secSplitL.y), UIVec2(mx0 + mw, my0 + mh),
                    ScaleAlpha(UI_COL32(42, 52, 40, 238), alpha),
                    1.0f * uiScale);

  // 岩と草の丘（5か所）
  constexpr float kHills[5][3] = {
      {-92.0f, 62.0f, 5.2f}, {-72.0f, 148.0f, 5.6f}, {96.0f, 52.0f, 5.0f},
      {82.0f, 162.0f, 5.4f}, {14.0f, 126.0f, 4.4f},
  };
  for (const auto &hl : kHills) {
    dl->AddCircleFilled(toPx(hl[0], hl[1]), hl[2] * mScale,
                        ScaleAlpha(UI_COL32(66, 78, 58, 210), alpha), 14);
  }

  // 本流（蛇行川・落ち着いたスチールブルー）
  constexpr int kRivSegs = 28;
  for (int i = 0; i < kRivSegs; ++i) {
    const float rx0 = kMinX + (kMaxX - kMinX) * (static_cast<float>(i) / kRivSegs);
    const float rx1 =
        kMinX + (kMaxX - kMinX) * (static_cast<float>(i + 1) / kRivSegs);
    dl->AddLine(toPx(rx0, Stage2RiverCenterZ(rx0)),
                toPx(rx1, Stage2RiverCenterZ(rx1)),
                ScaleAlpha(UI_COL32(68, 114, 136, 232), alpha), 3.6f * mScale);
  }

  // 本流の4本の橋
  constexpr float kMainBridgesX[4] = {-80.0f, -25.0f, 25.0f, 80.0f};
  for (float bx : kMainBridgesX) {
    const float bz = Stage2RiverCenterZ(bx);
    const UIVec2 bp = toPx(bx, bz);
    dl->AddRectFilled(UIVec2(bp.x - 2.6f * mScale, bp.y - 4.2f * mScale),
                      UIVec2(bp.x + 2.6f * mScale, bp.y + 4.2f * mScale),
                      ScaleAlpha(UI_COL32(188, 166, 122, 235), alpha), 1.0f);
  }

  // 分岐支流（西支流・東支流・北東渓流）
  const UIVec2 westBr[] = {toPx(-38, 114), toPx(-33, 99), toPx(-29.5f, 84),
                           toPx(-34.5f, 68), toPx(-38, 52), toPx(-35.5f, 33.4f)};
  for (int i = 0; i < 5; ++i) {
    dl->AddLine(westBr[i], westBr[i + 1],
                ScaleAlpha(UI_COL32(74, 120, 142, 215), alpha), 2.0f * mScale);
  }
  const UIVec2 eastBr[] = {toPx(52, 70), toPx(57.5f, 58), toPx(56, 48)};
  for (int i = 0; i < 2; ++i) {
    dl->AddLine(eastBr[i], eastBr[i + 1],
                ScaleAlpha(UI_COL32(74, 120, 142, 215), alpha), 2.0f * mScale);
  }
  const UIVec2 neBr[] = {toPx(62, 114), toPx(54, 100), toPx(51, 82)};
  for (int i = 0; i < 2; ++i) {
    dl->AddLine(neBr[i], neBr[i + 1],
                ScaleAlpha(UI_COL32(74, 120, 142, 205), alpha), 1.8f * mScale);
  }

  // 支流の4本の木橋
  constexpr float kCreekBridges[4][2] = {
      {-36.2f, 52.0f}, {-32.0f, 96.0f}, {56.2f, 58.0f}, {54.0f, 97.0f}};
  for (const auto &cb : kCreekBridges) {
    const UIVec2 bp = toPx(cb[0], cb[1]);
    dl->AddRectFilled(UIVec2(bp.x - 3.2f * mScale, bp.y - 1.8f * mScale),
                      UIVec2(bp.x + 3.2f * mScale, bp.y + 1.8f * mScale),
                      ScaleAlpha(UI_COL32(188, 166, 122, 225), alpha), 1.0f);
  }

  // 2つの森林の池
  dl->AddCircleFilled(toPx(-38.0f, 118.0f), 6.5f * mScale,
                      ScaleAlpha(UI_COL32(66, 112, 134, 228), alpha), 16);
  dl->AddCircleFilled(toPx(50.0f, 76.0f), 5.8f * mScale,
                      ScaleAlpha(UI_COL32(66, 112, 134, 228), alpha), 16);

  // 5つの出撃ポイント定義（スポットライト連動のため先に定義）
  struct PinSpec {
    int lzIdx;
    float wx, wz;
    const char8_t *label;
    float offX, offY;
  };
  constexpr PinSpec kPins[5] = {
      {-1,   0.0f,   0.0f, u8"初期地点",   8.0f,  -5.0f},
      { 3,   0.0f,  54.0f, u8"中央中継",   8.0f,  -5.0f},
      { 1,  84.0f,   4.0f, u8"東港LZ",   -34.0f,   8.0f},
      { 2, -90.0f, 118.0f, u8"西レーダー",  8.0f,  -5.0f},
      { 0,   0.0f, 212.0f, u8"北司令部",   8.0f,  -5.0f},
  };

  const UIVec2 mousePos = ui->GetMousePos();
  const bool inMapCanvas = allowClick &&
      (mousePos.x >= mx0 && mousePos.x <= mx0 + mw &&
       mousePos.y >= my0 && mousePos.y <= my0 + mh);

  // マウス直接スキャン or W/S＆右リストフォーカスで「触れた場所が照らされる」偵察スポットライト算出
  bool hasSpotlight = false;
  bool spotlightFromMouse = false;
  float spotWx = 0.0f;
  float spotWz = 0.0f;
  float spotRadiusW = 40.0f;
  if (inMapCanvas) {
    hasSpotlight = true;
    spotlightFromMouse = true;
    const float u = (mousePos.x - mx0) / (std::max)(1.0f, mw);
    const float v = (mousePos.y - my0) / (std::max)(1.0f, mh);
    spotWx = kMinX + u * (kMaxX - kMinX);
    spotWz = kMinZ + (1.0f - v) * (kMaxZ - kMinZ);
    spotRadiusW = 36.0f;
  } else if (externalInspectIdx >= -1) {
    for (const auto &pin : kPins) {
      if (pin.lzIdx == externalInspectIdx) {
        hasSpotlight = true;
        spotWx = pin.wx;
        spotWz = pin.wz;
        spotRadiusW = 42.0f;
        break;
      }
    }
  }

  // Fog of War（歩いた範囲は常時開示 ＋ マウス／W・Sでフォーカスした周辺は偵察スポットライトで即時スキャン開示！）
  // 高精細 48x48 サンプリング＋3段階フォグ＋水平RLE結合で滑らか＆完全不透明の未踏破暗幕を実現
  {
    constexpr int kSampW = 48;
    constexpr int kSampH = 48;
    const float cellPxW = mw / static_cast<float>(kSampW);
    const float cellPxH = mh / static_cast<float>(kSampH);
    const float worldStepX = (kMaxX - kMinX) / static_cast<float>(kSampW);
    const float worldStepZ = (kMaxZ - kMinZ) / static_cast<float>(kSampH);
    const float spotR0Sq = (spotRadiusW * 0.68f) * (spotRadiusW * 0.68f);
    const float spotR1Sq = spotRadiusW * spotRadiusW;
    const float spotR2Sq = (spotRadiusW * 1.22f) * (spotRadiusW * 1.22f);

    auto getFogTier = [&](int sx, int sz) -> int {
      const float wx = kMinX + (static_cast<float>(sx) + 0.5f) * worldStepX;
      const float wz = kMinZ + (static_cast<float>(sz) + 0.5f) * worldStepZ;
      if (stats.IsFogExplored(wx, wz)) {
        return 0; // 実際に歩いた踏破済みエリア（常時くっきり開示）
      }
      int tier = 3; // 完全不透明の未踏破ディープフォグ
      // 踏破済みエリアのすぐ外周1ステップを柔らかい境界フェードに
      if (stats.IsFogExplored(wx - worldStepX, wz) ||
          stats.IsFogExplored(wx + worldStepX, wz) ||
          stats.IsFogExplored(wx, wz - worldStepZ) ||
          stats.IsFogExplored(wx, wz + worldStepZ)) {
        tier = 2;
      }
      // マウスまたはW/Sフォーカス中の偵察スポットライトで一時的に霧を晴らす
      if (hasSpotlight) {
        const float dx = wx - spotWx;
        const float dz = wz - spotWz;
        const float dSq = dx * dx + dz * dz;
        if (dSq <= spotR0Sq) {
          tier = 0; // スポットライト中心：地形を鮮明にスキャン開示
        } else if (dSq <= spotR1Sq) {
          tier = (std::min)(tier, 1); // 中間リング：うっすら透過
        } else if (dSq <= spotR2Sq) {
          tier = (std::min)(tier, 2); // 外縁リング：柔らかい減衰
        }
      }
      return tier;
    };

    const uint32_t kTierCols[4] = {
        0u,
        ScaleAlpha(UI_COL32(16, 17, 15, 96), alpha),
        ScaleAlpha(UI_COL32(15, 16, 14, 184), alpha),
        ScaleAlpha(UI_COL32(14, 15, 13, 255), alpha),
    };

    for (int sz = 0; sz < kSampH; ++sz) {
      const float pyTop = my0 + static_cast<float>(kSampH - 1 - sz) * cellPxH;
      const float pyBot = pyTop + cellPxH;
      int sx = 0;
      while (sx < kSampW) {
        const int tier = getFogTier(sx, sz);
        if (tier == 0) {
          ++sx;
          continue;
        }
        int runEnd = sx + 1;
        while (runEnd < kSampW && getFogTier(runEnd, sz) == tier) {
          ++runEnd;
        }
        const float px0 = mx0 + static_cast<float>(sx) * cellPxW;
        const float px1 = mx0 + static_cast<float>(runEnd) * cellPxW;
        dl->AddRectFilled(
            UIVec2(px0 - 0.35f, pyTop - 0.35f),
            UIVec2(px1 + 0.35f, pyBot + 0.35f),
            kTierCols[tier]);
        sx = runEnd;
      }
    }

    // 偵察スポットライトの照準レンズ（落ち着いたフィールドブラス色）
    if (hasSpotlight) {
      dl->PushClipRect(UIVec2(mx0, my0), UIVec2(mx0 + mw, my0 + mh), true);
      const UIVec2 spPx = toPx(spotWx, spotWz);
      const float lensR = (spotRadiusW / (kMaxX - kMinX)) * mw;
      const uint32_t lensRingCol = ScaleAlpha(UI_COL32(214, 180, 108, 165), alpha);
      const uint32_t lensInnerCol = ScaleAlpha(UI_COL32(214, 180, 108, 52), alpha);
      dl->AddCircle(spPx, lensR, lensRingCol, 36, 1.3f * mScale);
      dl->AddCircle(spPx, lensR * 0.65f, lensInnerCol, 28, 1.0f * mScale);
      const float sweepAng = timeNow * 2.0f;
      dl->AddLine(spPx,
                  UIVec2(spPx.x + std::cos(sweepAng) * lensR,
                         spPx.y + std::sin(sweepAng) * lensR),
                  ScaleAlpha(UI_COL32(214, 180, 108, 110), alpha),
                  1.2f * mScale);
      const float tk = 5.0f * mScale;
      dl->AddLine(UIVec2(spPx.x - lensR - tk, spPx.y), UIVec2(spPx.x - lensR + tk * 0.5f, spPx.y), lensRingCol, 1.1f);
      dl->AddLine(UIVec2(spPx.x + lensR - tk * 0.5f, spPx.y), UIVec2(spPx.x + lensR + tk, spPx.y), lensRingCol, 1.1f);
      dl->AddLine(UIVec2(spPx.x, spPx.y - lensR - tk), UIVec2(spPx.x, spPx.y - lensR + tk * 0.5f), lensRingCol, 1.1f);
      dl->AddLine(UIVec2(spPx.x, spPx.y + lensR - tk * 0.5f), UIVec2(spPx.x, spPx.y + lensR + tk), lensRingCol, 1.1f);
      dl->PopClipRect();
    }

    // 地図の経緯グリッド線（極薄カーキグレー）
    const uint32_t gridCol = ScaleAlpha(UI_COL32(132, 130, 116, 22), alpha);
    for (int g = 1; g < 6; ++g) {
      const float gxPx = mx0 + mw * (static_cast<float>(g) / 6.0f);
      const float gyPx = my0 + mh * (static_cast<float>(g) / 6.0f);
      dl->AddLine(UIVec2(gxPx, my0), UIVec2(gxPx, my0 + mh), gridCol, 1.0f);
      dl->AddLine(UIVec2(mx0, gyPx), UIVec2(mx0 + mw, gyPx), gridCol, 1.0f);
    }
  }

  // Z = 74m 第1区画 / 第2区画 検問境界ライン
  for (float sxW = -130.0f; sxW < 126.0f; sxW += 16.0f) {
    dl->AddLine(toPx(sxW, 74.0f), toPx((std::min)(130.0f, sxW + 9.0f), 74.0f),
                ScaleAlpha(UI_COL32(194, 98, 72, 195), alpha), 1.4f * mScale);
  }
  dl->AddText(fontBody, 8.8f * mScale,
              UIVec2(mx0 + 5.0f * mScale, secSplitL.y - 12.0f * mScale),
              ScaleAlpha(UI_COL32(208, 132, 108, 225), alpha),
              reinterpret_cast<const char *>(u8"第2区画 (深部)"));
  dl->AddText(fontBody, 8.8f * mScale,
              UIVec2(mx0 + 5.0f * mScale, secSplitL.y + 3.0f * mScale),
              ScaleAlpha(UI_COL32(174, 182, 164, 210), alpha),
              reinterpret_cast<const char *>(u8"第1区画 (前哨)"));

  // BOSS / MID-BOSS の目印
  const UIVec2 midBossPt = toPx(0.0f, 64.5f);
  dl->AddCircleFilled(midBossPt, 2.8f * mScale,
                      ScaleAlpha(UI_COL32(214, 166, 74, 235), alpha), 10);
  const UIVec2 bossPt = toPx(0.0f, 186.0f);
  dl->AddCircleFilled(bossPt, 3.4f * mScale,
                      ScaleAlpha(UI_COL32(204, 72, 62, 240), alpha), 12);
  dl->AddText(fontBody, 8.8f * mScale,
              UIVec2(bossPt.x + 6.0f * mScale, bossPt.y - 5.0f * mScale),
              ScaleAlpha(UI_COL32(216, 112, 98, 235), alpha), "BOSS");

  const bool inMapBox =
      (mousePos.x >= x0 && mousePos.x <= x1 && mousePos.y >= y0 &&
       mousePos.y <= y1);
  if (outClickedMapArea && allowClick && inMapBox && ui->IsMouseClicked(0)) {
    *outClickedMapArea = true;
  }

  bool changedSelection = false;
  int inspectedLockedIdx = -1;
  UIVec2 selectedPt{};
  Vector2 selectedWorld{0.0f, 0.0f};
  bool hasSelectedPt = false;
  for (const auto &pin : kPins) {
    if (stats.selectedForwardLZ == pin.lzIdx &&
        stats.IsForwardLZUnlocked(pin.lzIdx)) {
      selectedPt = toPx(pin.wx, pin.wz);
      selectedWorld = {pin.wx, pin.wz};
      hasSelectedPt = true;
      break;
    }
  }

  float inspectedDistM = 0.0f;
  const float hitRad = 18.0f * mScale;
  for (const auto &pin : kPins) {
    const UIVec2 pt = toPx(pin.wx, pin.wz);
    const bool unlocked = stats.IsForwardLZUnlocked(pin.lzIdx);
    const bool selected = (stats.selectedForwardLZ == pin.lzIdx) && unlocked;
    const float ddx = mousePos.x - pt.x;
    const float ddy = mousePos.y - pt.y;
    const bool pinHovered = allowClick && (ddx * ddx + ddy * ddy <= hitRad * hitRad);
    if (pinHovered && outHoveredPinIdx) {
      *outHoveredPinIdx = pin.lzIdx;
    }
    const bool hovered = pinHovered || (!unlocked && externalInspectIdx == pin.lzIdx);

    if (hovered && !unlocked) {
      inspectedLockedIdx = pin.lzIdx;
      inspectedDistM = std::hypot(pin.wx - selectedWorld.x, pin.wz - selectedWorld.y);
      if (pinHovered && ui->IsMouseClicked(0)) {
        TacticalAudio::Play2D("Resources/Audio/SE_UI_Hover.wav", 0.45f);
      }
    }
    if (pinHovered && unlocked && ui->IsMouseClicked(0)) {
      stats.selectedForwardLZ = pin.lzIdx;
      stats.SaveStash();
      TacticalAudio::Play2D("Resources/Audio/SE_UI_Click.wav", 0.55f);
      changedSelection = true;
    }

    const float r = (selected ? 5.6f : (hovered ? 5.2f : 4.4f)) * mScale;
    if (selected) {
      dl->AddCircle(pt, (8.6f + 2.6f * pulse) * mScale,
                    ScaleAlpha(UI_COL32(232, 190, 92, static_cast<int>(210 - 80 * pulse)), alpha),
                    20, 1.6f * mScale);
      dl->AddCircleFilled(pt, r, ScaleAlpha(UI_COL32(232, 190, 92, 255), alpha), 16);
      dl->AddCircle(pt, r, ScaleAlpha(UI_COL32(24, 22, 18, 255), alpha), 16, 1.3f * mScale);
    } else if (unlocked) {
      dl->AddCircleFilled(pt, r,
                          ScaleAlpha(hovered ? UI_COL32(242, 232, 206, 255)
                                             : UI_COL32(214, 206, 186, 240), alpha),
                          14);
      dl->AddCircle(pt, r, ScaleAlpha(UI_COL32(24, 24, 20, 240), alpha), 14, 1.2f * mScale);
    } else {
      // 未解放ヘリポート：落ち着いたストーンアイボリー枠＋十字マーク
      const uint32_t lockRing = hovered ? UI_COL32(226, 212, 174, 250) : UI_COL32(158, 156, 144, 215);
      const uint32_t lockFill = hovered ? UI_COL32(58, 54, 42, 238) : UI_COL32(28, 30, 26, 225);
      if (hovered) {
        if (hasSelectedPt) {
          dl->AddLine(selectedPt, pt, ScaleAlpha(UI_COL32(214, 180, 108, 175), alpha), 1.4f * mScale);
        }
        dl->AddCircle(pt, (9.0f + 2.4f * pulse) * mScale,
                      ScaleAlpha(UI_COL32(226, 200, 134, 225), alpha), 18, 1.5f * mScale);
      }
      dl->AddCircleFilled(pt, r * 0.92f, ScaleAlpha(lockFill, alpha), 12);
      dl->AddCircle(pt, r * 0.92f, ScaleAlpha(lockRing, alpha), 12, 1.3f * mScale);
      const float cs = 2.2f * mScale;
      dl->AddLine(UIVec2(pt.x - cs, pt.y), UIVec2(pt.x + cs, pt.y), ScaleAlpha(lockRing, alpha), 1.1f * mScale);
      dl->AddLine(UIVec2(pt.x, pt.y - cs), UIVec2(pt.x, pt.y + cs), ScaleAlpha(lockRing, alpha), 1.1f * mScale);
    }

    const uint32_t lblCol =
        selected ? UI_COL32(244, 216, 138, 255)
                 : (unlocked ? UI_COL32(226, 222, 210, 240)
                             : (hovered ? UI_COL32(236, 224, 194, 250)
                                        : UI_COL32(168, 166, 156, 215)));
    dl->AddText(fontBody, 9.5f * mScale,
                UIVec2(pt.x + pin.offX * mScale, pt.y + pin.offY * mScale),
                ScaleAlpha(lblCol, alpha),
                reinterpret_cast<const char *>(pin.label));
  }

  // マップ下部ステータス帯
  if (mScale >= 1.25f) {
    const float footH = 19.0f * uiScale;
    const float fy0 = my0 + mh - footH;
    dl->AddRectFilled(UIVec2(mx0, fy0), UIVec2(mx0 + mw, my0 + mh),
                      ScaleAlpha(UI_COL32(20, 21, 18, 232), alpha), 1.0f * uiScale);
    if (inspectedLockedIdx >= 0) {
      char recBuf[160];
      std::snprintf(recBuf, sizeof(recBuf), "%s (%dm)  %s",
                    stats.GetForwardDeployLabel(inspectedLockedIdx),
                    static_cast<int>(inspectedDistM),
                    reinterpret_cast<const char *>(u8"未解放 — 現地到達で解放"));
      dl->AddText(fontBody, 11.0f * uiScale,
                  UIVec2(mx0 + 6.0f * uiScale, fy0 + 3.5f * uiScale),
                  ScaleAlpha(UI_COL32(224, 206, 164, 245), alpha), recBuf);
    } else if (spotlightFromMouse) {
      char scanBuf[160];
      std::snprintf(scanBuf, sizeof(scanBuf), "%s  X:%+d Z:%+d  %s",
                    (spotWz > 74.0f) ? reinterpret_cast<const char *>(u8"第2区画")
                                     : reinterpret_cast<const char *>(u8"第1区画"),
                    static_cast<int>(spotWx), static_cast<int>(spotWz),
                    stats.IsFogExplored(spotWx, spotWz)
                        ? reinterpret_cast<const char *>(u8"踏破済")
                        : reinterpret_cast<const char *>(u8"未踏破"));
      dl->AddText(fontBody, 10.8f * uiScale,
                  UIVec2(mx0 + 6.0f * uiScale, fy0 + 3.8f * uiScale),
                  ScaleAlpha(UI_COL32(206, 202, 190, 235), alpha), scanBuf);
    } else {
      dl->AddText(fontBody, 10.5f * uiScale,
                  UIVec2(mx0 + 6.0f * uiScale, fy0 + 4.0f * uiScale),
                  ScaleAlpha(UI_COL32(174, 172, 162, 220), alpha),
                  reinterpret_cast<const char *>(u8"選択中(黄) / 解放済(白) / 未解放(枠)   歩いた範囲を自動記録"));
    }
  }

  // マップ外枠ライン＆方位 N
  dl->AddRect(UIVec2(mx0, my0), UIVec2(mx0 + mw, my0 + mh),
              ScaleAlpha(UI_COL32(104, 104, 92, 175), alpha), 1.0f * uiScale,
              UIDrawFlags_None, 1.0f * uiScale);
  dl->AddText(fontSub, 9.5f * mScale,
              UIVec2(mx0 + mw - 14.0f * mScale, my0 + 2.0f * mScale),
              ScaleAlpha(UI_COL32(204, 200, 188, 220), alpha), "N");

  return changedSelection;
}

} // namespace DeployMapWidget
