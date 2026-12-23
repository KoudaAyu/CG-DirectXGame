<div align="center">

# ダッシュダック / Baziru3 Engine

**自作 DirectX 12 エンジンで構築した 3D 戦術脱出シューター**  
C++20 / DirectX 12 / HLSL / XAudio2 / Blender（個人制作）

[![DebugBuild](https://github.com/KoudaAyu/CG-DirectXGame/actions/workflows/DebugBuild.yml/badge.svg?branch=master)](https://github.com/KoudaAyu/CG-DirectXGame/actions/workflows/DebugBuild.yml)
[![DevelopmentBuild](https://github.com/KoudaAyu/CG-DirectXGame/actions/workflows/Development.yml/badge.svg?branch=master)](https://github.com/KoudaAyu/CG-DirectXGame/actions/workflows/Development.yml)
[![ReleaseBuild](https://github.com/KoudaAyu/CG-DirectXGame/actions/workflows/Release.yml/badge.svg?branch=master)](https://github.com/KoudaAyu/CG-DirectXGame/actions/workflows/Release.yml)

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![DirectX 12](https://img.shields.io/badge/Graphics-DirectX%2012%20%2F%20HLSL-107C10?style=flat-square)
![Audio](https://img.shields.io/badge/Audio-XAudio2-5C2D91?style=flat-square)
![Tooling](https://img.shields.io/badge/Level%20Pipeline-Blender%20%E2%86%92%20Python%20JSON-F5792A?style=flat-square&logo=blender&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Windows%20x64-0078D6?style=flat-square)

<br>

<img src="images/readme/hero_title.jpg" alt="ダッシュダック タイトル画面" width="100%">

</div>

---

## 概要

**『ダッシュダック』** は、強襲ヘリで戦地へ降下し、分隊連携する敵兵と交戦しながら高額物資を回収し、ヘリポートを 5 秒間防衛して生還を目指す **3D 戦術脱出シューター** です。  
描画・衝突・経路探索・音声を担う自作 DirectX 12 エンジン **`Baziru3_Engine`**（214 ファイル）と、ゲーム固有ロジックの **`Application`**（72 ファイル）の 2 層構成で開発しています。

> **設計で重視した軸**
> - **操作の手触りと納得感**：CCD 連続線分 OBB 判定と照準レーザーの完全同期、操作に即応する演出・SE・フィードバック
> - **実プレイからの課題解決**：無線線/文字タグ廃止→3D 装備識別、森林での自機消失→2 パス描画順制御、蛍光 UI 廃止→専用 2D UI 基盤自作
> - **計測に基づく最適化**：Release x64 (`/O2`) 実測でロード時間 **22.2 倍高速化**・VRAM **97.2% 削減**・UI 転送 **143.4 倍高速化**

---

## 実機スクリーンショット

<table>
  <tr>
    <td width="50%" align="center">
      <img src="images/readme/gameplay_obb_laser.jpg" alt="CCD/OBB衝突と照準レーザー同期・自作HUD" width="100%"><br>
      <sub><b>CCD 連続線分 OBB × 照準レーザー同期 ＆ 自作 2D 戦術 HUD</b></sub>
    </td>
    <td width="50%" align="center">
      <img src="images/readme/stage2_deploy_fog.jpg" alt="48x48 戦場の霧 作戦地図と装備支給" width="100%"><br>
      <sub><b>48×48 水平 RLE「戦場の霧」作戦地図 ＆ 解放 LZ 選択・装備支給</b></sub>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="images/readme/stage2_tree_obb.jpg" alt="2パス樹木透過フェードと回転コンテナOBB表面一致" width="100%"><br>
      <sub><b>2 パス樹木透過フェード ＆ 回転コンテナ OBB 表面一致・分隊交戦</b></sub>
    </td>
    <td width="50%" align="center">
      <img src="images/readme/cinematic_heli_drop.jpg" alt="強襲ヘリ降下シネマティック演出" width="100%"><br>
      <sub><b>強襲ヘリ降下シネマティック演出（GPU バッファ共有適用）</b></sub>
    </td>
  </tr>
</table>

---

## ゲームサイクル ＆ ステージ規模

```mermaid
flowchart LR
    A["1. 出撃準備・地図<br/>解放LZ選択 / RUB装備支給"] --> B["2. 強襲ヘリ降下<br/>装備状態で即座に作戦開始"]
    B --> C["3. 探索・分隊交戦<br/>敵6兵科と交戦 / 物資回収"]
    C --> D["4. 5秒防衛脱出<br/>ヘリポートで信号弾を展開"]
    D --> E["5. 拠点へ持ち帰り<br/>資金・踏破地図・LZ永続化"]
    E -. 次回出撃へ引き継ぎ .-> A
```

| 項目 | Stage 1（演習場） | Stage 2（広域レイド） |
| :--- | :--- | :--- |
| **マップ広さ** | 約 `65m × 78m` | **`261m × 285m`（約 15 倍面積）** |
| **配置オブジェクト** | 177 件（障害物 167） | **1,113 件（障害物 1,062・樹木 377）** |
| **敵スポーン / 脱出 LZ** | 4 体 / 脱出 1 箇所 | **43 体（敵 6 兵科・中ボス＆BOSS）/ 4 LZ** |
| **NavMesh セル幅** | `1.0 m` | **`4.0 m`（4 本の橋の X 座標へ整列）** |

---

## 実測ベンチマーク（Release x64 `/O2`）

同一 PC・Stage 2 実データ（1,113 配置・障害物 1,062 個・樹木 377 本・実 OBJ 17 種）での最適化前後比較です。

| 最適化項目 | Before（最適化前） | After（最適化後） | 改善効果 | 手法 |
| :--- | :--- | :--- | :--- | :--- |
| **GPU アトラス部分転送** | `619.7 μs` / `16.0 MB` 全転送 | **`4.3 μs`** / **`0.25 MB`** | **143.4 倍高速化**<br>（帯域 `-98.4%`） | Dirty 行帯域のみ `CopyTextureRegion` |
| **OBJ 読込 ＆ GPU VB 共有** | `698.2 ms` / `52.52 MB`（1,062 個別） | **`15.4 ms`** / **`1.46 MB`**（17 種共有） | **45.2 倍高速化**<br>（VRAM `-97.2%`） | `Object3d::InitializeShared` で VB/IB 共有 |
| **sRGB → Linear 色補正** | `229.7 μs/F`（`std::pow` × 1 万頂点） | **`5.3 μs/F`** | **43.4 倍高速化**<br>（`-97.7%`） | 起動時に 256 段 LUT を事前計算し `O(1)` 参照 |
| **NavMesh ベイク** | `2,156.7 ms`（74,385 ノード / 1.0m） | **`113.1 ms`**（4,752 ノード / 4.0m） | **19.1 倍高速化**<br>（`-94.8%`） | 橋 X 座標への 4.0m 整列＋外周フェンス 190 本除外 |
| **戦場の霧 48×48 RLE** | `2,304` 矩形（探索 11% 時 `1,989`） | **`48` 矩形**（探索 11% 時 **`137`**） | **最大 `-97.9%`**<br>（実戦 `-93.1%`） | 4 段階量子化＋水平 RLE 結合＋`0.35px` 重なり補正 |
| **OBB レイキャスト（CCD）** | `37.03 μs/ray`（1F 30 本 `1.12 ms`） | **`4.75 μs/ray`**（1F **`0.15 ms`**） | **7.8 倍高速化**<br>（棄却率 `99.74%`） | 保守 AABB 早期棄却＋無回転/Y 回転分岐＋3 軸スラブ交差 |
| **2 パス樹木透過フェード** | `1.65 μs/F`（Z 書込で自機消失） | **`1.10 μs/F`**（Pass 2 平均 1% 未満） | **自機消失を解消** | 非樹木即 return＋XZ 内積射影＋2 パス描画順分離 |

---

## 2 層アーキテクチャ

DirectX 12 の描画・衝突・経路探索・音声などの汎用基盤を **`Baziru3_Engine`** へ集約し、ゲーム固有の AI・HUD・ステージ制御を **`Application`** へ分離しています。

```mermaid
flowchart TD
    subgraph APP["Application 層（ゲームロジック・72ファイル）"]
        A1["Scene / Loop<br/>GamePlayScene / Title / Clear / Over"]
        A2["分隊AI・敵6兵科<br/>Enemy / MovingEnemy / BFS分隊編成"]
        A3["戦闘・衝突・環境<br/>Combat / Collision / Environment / Loot"]
        A4["自作 2D UI 基盤<br/>TacticalUICanvas / HUD / DeployMapWidget"]
        A5["データ駆動・永続化<br/>Stage JSON / RaidStats"]
    end

    subgraph ENG["Baziru3_Engine 層（自作 DirectX 12 基盤・214ファイル）"]
        E1["DX12 Renderer<br/>Object3d Shared / Particle / Sprite / GpuProfiler"]
        E2["Physics & AI<br/>CollisionManager / OBB / NavMesh A* / BehaviorTree"]
        E3["Core & IO & Audio<br/>ConstantBufferAllocator / StackAllocator / JsonSafeLoader / XAudio2"]
    end

    subgraph LOW["OS / GPU API ＆ 外部ライブラリ（最小限定）"]
        L1["DirectX 12 / HLSL / GDI / XAudio2"]
        L2["DirectXTex / assimp / nlohmann/json<br/>Dear ImGui（Debug 専用・Release 除外）"]
    end

    APP --> ENG --> LOW
```

---

## 主な実装ポイント ＆ ソースコード案内

各項目から該当の C++ ソースコードへ直接移動できます。

### 1. CCD 連続線分 OBB 衝突判定 ＆ 照準レーザー同期
- 参照コード：[CollisionSystem.h](project/Application/Scene/GameScene/CollisionSystem.h) / [CollisionSystem.cpp](project/Application/Scene/GameScene/CollisionSystem.cpp) / [GamePlayHUD.cpp](project/Application/Scene/GameScene/GamePlayHUD.cpp)
- 弾丸 CCD 線分・照準レーザー・死亡カメラ回避の 3 系統すべてで同一の Obstacle OBB 形状と `CheckRayBoxIntersection` を共有し、「レーザーは通るのに弾は壁に当たる」ズレと厚さ `0.15m` 薄板のすり抜けを構造上解消しました。
- <details>
  <summary>詳細（X 字柵の対角 OBB 化・3 段階高速化）</summary>

  - X 字フェンスを ±30° 回転した 2 枚の薄い OBB で構成し、板の隙間狙撃に対応。
  - `boundR = ex + ey + ez` の保守 AABB で **99.74%** を `O(1)` 早期棄却し、無回転は射影省略・Y 回転は単一行列へ分岐することで、最適化前後 100% ヒット一致のまま **7.8 倍高速化**（1F 30 レイ `0.15 ms`）を達成。
  </details>

### 2. 自作 2D UI 描画基盤（`TacticalUICanvas`）＆ 戦場の霧 RLE
- 参照コード：[TacticalUICanvas.h](project/Application/UI/TacticalUICanvas.h) / [TacticalUICanvas.cpp](project/Application/UI/TacticalUICanvas.cpp) / [DeployMapWidget.h](project/Application/Scene/GameScene/DeployMapWidget.h)
- Release ビルドから Dear ImGui を完全に除外するため、約 1,975 行の専用 2D キャンバスを自作。
- <details>
  <summary>詳細（部分転送アトラス・sRGB LUT・3 重リングバッファ・霧 RLE）</summary>

  - **動的グリフアトラス部分転送**：初出文字のみ GDI で生成し、変更行（`atlasDirtyYMin..Max`）だけ `CopyTextureRegion` で GPU 転送（`16.0 MB → 0.25 MB` / **143.4 倍高速化**）。
  - **和欧フォント合成 ＆ 256 段 sRGB→Linear LUT**：ASCII は Bahnschrift、日本語は Yu Gothic に振り分けて縦位置を補正し、sRGB BackBuffer での二重ガンマ白飛びを LUT の `O(1)` 参照で解消。
  - **動的 VB/IB 3 重リングバッファ**：`kFrameSlots = 3` で CPU/GPU 競合ストールを回避し、左上 1px 白領域（`whiteUv_`）の共有で図形と文字を単一 SRV バッチ描画。
  - **戦場の霧 水平 RLE**：32×32 踏破記録を 48×48・4 段階透過度へ量子化し、同行連続区間を 1 矩形へ結合（最大 **-97.9% 削減**）＋ `0.35px` 拡張で拡縮時の 1px 隙間チラつきを防止。
  </details>

### 3. 敵 6 兵科の 3D 装備識別 ＆ 分隊連携 AI
- 参照コード：[GamePlayScene.cpp](project/Application/Scene/GameScene/GamePlayScene.cpp) / [Enemy.h](project/Application/Enemy/Enemy.h) / [Enemy.cpp](project/Application/Enemy/Enemy.cpp) / [MovingEnemy.cpp](project/Application/Enemy/MovingEnemy.cpp)
- 距離 BFS（半径 `26m`・最大 6 名）でロード時に自動分隊編成し、階級最上位を分隊長に任命。`0.35` 秒周期で **正面制圧（Suppress）・左右挟撃（Flank ±9.5m）・隙突き一斉突撃（Advance）** を動的配分します。
- 分隊長を先に撃破すると **5.5 秒間の「統率崩壊（Broken）」** が発生し、残存兵の照準速度 `0.58` 倍・発射レート `0.65` 倍へ低下。文字タグや無線線を廃止し、キャップ・鉄ヘルメット・赤ベレー・アルティン重装メット等の 3D 装備で優先撃破対象を直感的に識別できるよう改善しました。

### 4. 広域ステージ JSON パイプライン・GPU バッファ共有・2 パス樹木透過
- 参照コード：[Obstacle.cpp](project/Application/Obstacle.cpp) / [Object3d.cpp](project/Baziru3_Engine/Graphics/3D/Object/Object3d.cpp) / [export_blender_layout.py](docs/tools/export_blender_layout.py) / [RaidStats.cpp](project/Application/Scene/GameScene/RaidStats.cpp)
- Blender（右手系 Z-up）の配置データを Python で DirectX 12（左手系 Y-up）の JSON へ出力し、1,113 件の配置調整を再ビルド不要化。
- `Object3d::InitializeShared` で 17 種のマスターモデルから VB/IB を非所有共有し、VRAM を **97.2% 削減**。森林の遮蔽樹木は XZ 内積射影で抽出し、`Pass 1（不透明）→ キャラ → Pass 2（透過中の木のみ）` の 2 パス描画で Z テストによる自機消失を解消しています。

### 5. 自作 DirectX 12 エンジン基盤（メモリ管理・GPU プロファイラ・安全 JSON）
- **メモリ管理**：[ConstantBufferAllocator.cpp](project/Baziru3_Engine/Core/Base/Allocator/ConstantBufferAllocator.cpp) / [StackAllocator.cpp](project/Baziru3_Engine/Core/Base/Allocator/StackAllocator.cpp)（永続マップ・フレーム一時確保で実行中の動的メモリ確保を排除）
- **GPU 負荷計測**：[GpuProfiler.cpp](project/Baziru3_Engine/Graphics/Graphics/GpuProfiler.cpp)（DirectX 12 タイムスタンプクエリで各描画パスの GPU 実行負荷を ms 単位で計測）
- **例外安全ロード**：[JsonSafeLoader.cpp](project/Baziru3_Engine/Framework/IO/JsonSafeLoader.cpp)（旧セーブやキー欠損時も既定値フォールバックで安全に起動継続）
- **3D 衝突基盤**：[CollisionManager.cpp](project/Baziru3_Engine/Framework/Collision/CollisionManager.cpp)

---

## ビルド・実行方法

### 動作要件
- Windows 10 / 11 (x64)
- Visual Studio 2022（C++ デスクトップ開発・Windows SDK）
- DirectX 12 対応 GPU

### ビルド手順
1. `project/DirectXGame.sln` を Visual Studio 2022 で開きます。
2. ソリューション構成を **`Release / x64`**（デバッグ UI を使う場合は `Debug / x64`）に設定してビルド・実行します。
   - Release ビルドでは Dear ImGui が除外され、自作 2D UI 基盤（`TacticalUICanvas`）のみで動作します。
   - 出力先：`generated/output/Release/DirectXGame.exe`

### 基本操作
| 入力 | 操作 |
| :--- | :--- |
| `W` `A` `S` `D` | 移動 |
| `マウス移動` / `左クリック` | 照準 / 射撃 |
| `SPACE` | 回避 / 決定・演出スキップ |
| `R` / `Q` | リロード / 救急キット回復 |
| `M` | 作戦地図（戦場の霧・踏破履歴の確認） |
| `F` | ヘリポート上で 5 秒防衛脱出を開始 |

---

## 外部ライブラリ

| ライブラリ | 用途 |
| :--- | :--- |
| **DirectXTex** | テクスチャ読込・変換 |
| **assimp** | 3D モデル（`.obj` 等）読込 |
| **nlohmann/json** | ステージ定義・セーブデータ JSON パース |
| **Dear ImGui** | 開発デバッグ専用（Release ビルドでは完全除外） |
