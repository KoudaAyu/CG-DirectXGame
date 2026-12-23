# ダッシュダック / Baziru3 Engine（C++20 / DirectX 12）

[![DebugBuild](https://github.com/KoudaAyu/CG-DirectXGame/actions/workflows/DebugBuild.yml/badge.svg?branch=master)](https://github.com/KoudaAyu/CG-DirectXGame/actions/workflows/DebugBuild.yml)
[![DevelopmentBuild](https://github.com/KoudaAyu/CG-DirectXGame/actions/workflows/Development.yml/badge.svg?branch=master)](https://github.com/KoudaAyu/CG-DirectXGame/actions/workflows/Development.yml)
[![ReleaseBuild](https://github.com/KoudaAyu/CG-DirectXGame/actions/workflows/Release.yml/badge.svg?branch=master)](https://github.com/KoudaAyu/CG-DirectXGame/actions/workflows/Release.yml)

自作 DirectX 12 エンジン **Baziru3 Engine** と、その上で構築した 3D 戦術脱出シューター **『ダッシュダック』** のリポジトリです。  
エンジン層（`Baziru3_Engine`）とゲーム層（`Application`）を分離し、衝突判定・描画負荷・UI 基盤・分隊連携 AI の設計および実測ベースの最適化を行っています。

---

## ゲーム概要（『ダッシュダック』）

- **ジャンル**：3D 戦術脱出シューター（個人制作）
- **開発環境**：C++20 / DirectX 12 / HLSL / XAudio2 / Blender
- **ステージ構成**：
  - **Stage 1（演習場）**：`65m × 78m` / 操作習得向けステージ
  - **Stage 2（広域レイド）**：`261m × 285m`（約 15 倍面積）/ 障害物 1,062 件・敵 6 兵科 43 体・4 箇所の脱出ヘリポート・中ボス／最深部 BOSS
- **ゲームサイクル**：出撃準備（踏破地図＆装備購入） → 強襲ヘリ降下 → 探索・分隊交戦 → ヘリポート 5 秒防衛脱出 → 拠点へ資金・踏破地図・解放 LZ を永続化

---

## 主な技術トピック・最適化成果

| 分野 | 実装内容 | 実測効果（Release x64 `/O2`） |
| :--- | :--- | :--- |
| **衝突判定（CCD / OBB）** | 弾丸 CCD 線分と照準レーザーで同一 OBB スラブ交差を共有、X 字柵を ±30° の 2 枚 OBB 化、保守 AABB 早期棄却＋回転分岐最適化 | 1 レイ `37.03 μs → 4.75 μs`（**7.8 倍高速化** / 保守 AABB 棄却率 **99.74%** / 1F 30 レイ `0.15 ms`） |
| **広域ステージ最適化** | Blender 配置 → Python JSON 出力、`Object3d::InitializeShared` による VB/IB 共有、橋 X 座標整列 4.0m NavMesh＋外周除外 | OBJ 読込 **45.2 倍高速化** / VRAM **97.2% 削減**（`52.52 MB → 1.46 MB`）/ NavMesh ベイク **19.1 倍高速化**（`2.16 秒 → 0.11 秒`） |
| **自作 2D UI 基盤** | Release 版から Dear ImGui 依存を除外した専用 2D キャンバス（`TacticalUICanvas`）、Dirty 行のみ `CopyTextureRegion` 部分転送、256 段 sRGB→Linear LUT、3 重リングバッファ | グリフアトラス転送 **143.4 倍高速化**（`619.7 μs → 4.3 μs`）/ sRGB 変換 **43.4 倍高速化** |
| **戦場の霧（Fog of War）** | 32×32 踏破履歴を 48×48・4 段階透過度へ再サンプリング＋水平 RLE 矩形結合＋`0.35px` 重なり補正、`JsonSafeLoader` で例外安全永続化 | 描画矩形数 `2,304 → 48`（**最大 97.9% 削減** / 探索 11% 時 `-93.1%`） |
| **分隊連携 AI・敵 6 兵科** | 距離 BFS（26m / 最大 6 名）で分隊自動編成、0.35 秒周期で制圧・左右挟撃・一斉突撃を配分、分隊長撃破で 5.5 秒間の「統率崩壊」、3D 装備で兵科識別 | 視認性を損なう無線線・文字タグを廃止し、3D シルエットと行動変化で戦況を伝達 |
| **森林 2 パス樹木透過** | カメラ〜自機線分への XZ 内積射影で遮蔽木を抽出し指数補間フェード、`Pass 1（不透明）→ キャラ → Pass 2（透過木）` の描画順制御 | Z バッファによる自機消失バグを PSO 変更なしで解消（CPU 判定 `1.10 μs/F`） |

---

## 2 層アーキテクチャと主要ソースコード

```text
project/
├── Application/                          # ゲーム固有ロジック（72ファイル）
│   ├── Scene/GameScene/
│   │   ├── GamePlayScene.h / .cpp        # 進行統括・BFS分隊編成・戦術AI司令・2パス描画制御
│   │   ├── CollisionSystem.h / .cpp      # CCD連続線分OBBスラブ交差・保守AABB棄却・レーザー同期
│   │   ├── DeployMapWidget.h             # 48×48 戦場の霧 水平RLE圧縮・作戦地図ウィジェット
│   │   ├── CombatSystem.h / .cpp         # 弾道・排莢・着水演出
│   │   ├── EnvironmentSystem.h / .cpp    # 地形・河川・自然環境演出
│   │   ├── LootSystem.h / .cpp           # 戦利品・ドロップ管理
│   │   ├── GamePlayHUD.h / .cpp          # 戦術HUD・照準レーザー描画
│   │   └── RaidStats.h / .cpp            # 拠点スタッシュ・32×32踏破ビット列永続化
│   ├── Enemy/
│   │   ├── Enemy.h / .cpp                # 敵6兵科・3D装備・統率崩壊反映
│   │   └── MovingEnemy.h / .cpp          # 挟撃・A*経路追尾・パトロール制御
│   ├── UI/
│   │   └── TacticalUICanvas.h / .cpp     # 自作2D UI基盤（Dirty行部分転送・sRGB LUT・3重バッファ）
│   └── Obstacle.cpp                      # 障害物・GPUバッファ共有・2パス樹木透過フェード
└── Baziru3_Engine/                       # 自作DirectX 12エンジン層（214ファイル）
    ├── Graphics/3D/Object/Object3d.*     # InitializeShared によるGPU頂点/索引バッファ共有
    ├── Core/Base/Allocator/              # ConstantBufferAllocator / StackAllocator
    ├── Graphics/Graphics/GpuProfiler.*   # DX12 タイムスタンプクエリによるGPU負荷計測
    ├── Framework/Collision/              # CollisionManager（3D衝突基盤）
    └── Framework/IO/JsonSafeLoader.*     # 破損・キー欠損時の例外安全JSONローダ
```

---

## ビルド・実行方法

1. Visual Studio 2022（Windows 10/11 SDK、x64 ツールセット）で `project/DirectXGame.sln` を開きます。
2. 構成を **`Release / x64`**（または `Debug / x64`）に設定してビルド・実行してください。
   - Release ビルドでは Dear ImGui を除外し、自作 UI 基盤（`TacticalUICanvas`）のみで動作します。
   - 実行ファイルは `generated/output/Release/` に出力されます。

### 基本操作
- `WASD`：移動 / `マウス`：照準 / `左クリック`：射撃 / `SPACE`：回避・決定
- `R`：リロード / `Q`：回復 / `M`：作戦地図 / `F`：ヘリポートで脱出要請

---

## 外部ライブラリ

- **DirectXTex**（テクスチャ読込）
- **assimp**（3D モデル読込）
- **nlohmann/json**（JSON パース）
- **Dear ImGui**（Debug ビルド専用・Release ビルドでは除外）
