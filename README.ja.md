# FlyJSim Boeing 727-100 V3.31 — X-Plane 12 互換スクリプト・性能マニュアル

[English](README.md) | [简体中文](README.zh.md) | [Deutsch](README.de.md) | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md) | **日本語** | [한국어](README.ko.md)

> **X-Plane 12 向け FlyJSim 727-100 V3.31 (`B721`) の非公式コミュニティ互換スクリプト、実測性能マニュアル、コックピット用バグカードおよび技術ギャップ分析です。**  
> **フライトシミュレーション専用です。FlyJSim および Laminar Research とは関係ありません。**  
> 本リポジトリには、著作権で保護された `.acf`、`.afl`、`.obj`、テクスチャ、音声、暗号化 SASL モジュールは一切含まれていません。

---

## 内容

| パス | 説明 |
| :--- | :--- |
| `scripts/FJS721_XP12_Trim.lua` | SASL オーバーライド下での水平尾翼トリム同期および XP12 1100 ローダーのエンジン既定値補正（高度別 `acf_throtmax_FWD`、4 点 JT8D-9 TSFC、アイドル燃料流量）。 |
| `scripts/FJS721_XP12_AP.lua` | `FJS721/AP/*` 配下のバインド可能な SP-50 オートパイロットコマンド 11 個。 |
| `scripts/FJS721_XP12_Gauges.lua` | 低流量域（`< 1,350 lb/h`）の燃料流量計指針表示補正（表示のみ）。 |
| [`scripts/FJS721_XP12_Oil.lua`](docs/OIL_INDICATION.md) | 地上始動時の油圧表示補正（試験版）。 |
| `docs/FJS727-100_XP12_Performance_Manual_EN.pdf` | 15 ページ A5 縦・純データ性能マニュアル（英語版、赤字フッター `FOR FLIGHT SIMULATION ONLY`）。 |
| `docs/FJS727-100_XP12_Performance_Manual_ZH.pdf` | 15 ページ A5 縦・純データ性能マニュアル（中国語版）。 |
| `docs/FJS727-100_XP12_Bug_Cards_EN.pdf` | 印刷用 3 ページ A5 コックピット記入カード（離陸/上昇・巡航・着陸、英語）。 |
| `docs/FJS727-100_XP12_Bug_Cards_ZH.pdf` | 印刷用 3 ページ A5 コックピット記入カード（中国語）。 |
| `docs/GAP_ANALYSIS_ZH.md` | 実機 727-100 / JT8D-9 との差分・技術分析（中国語）。 |
| `data/FJS727-100_XP12_Performance_Data.json` | Round 6 定常実測データセット（低高度 `56`、高高度 `290`、`Mmax` `23`、静止離陸 `72`、上昇 `63`）。 |
| `data/csv/*.csv` | CSV 形式の性能表データ。 |

---

## インストール方法

1. 正規の **FlyJSim 727 Series Pro V3.31**（`_FJS_727_Series_Pro_100_V3.31/727-100.acf`）と **FlyWithLua** が X-Plane 12 に導入済みであることを確認してください。
2. `scripts/` 内の 4 つのスクリプトを以下にコピーします：
   ```text
   <X-Plane 12>/Resources/plugins/FlyWithLua/Scripts/
   ```
3. すべてのスクリプトは `PLANE_ICAO == "B721"` および `_fjs_727_series_pro_100_v3.31` フォルダを厳密にチェックするため、他機体には影響しません。

---

## 既知の制限

- **最大定常水平飛行マッハ数**：翼型 `Mcrit = 0.900` でも、`acf_fuse_cd = 0.065` が SASL により強制されるため `Mmax = 0.877–0.878`（`FL290–FL310 @ 100k lb`）が上限となります。
- **高高度 SP-50 `ALT HOLD` の微振動**：暗号化 SASL 内の SP-50 により約 `1.1 Hz` / `±0.030` のトリム限界振動が発生します（`avgQ ≈ 0.17–0.20 °/s`、昇降舵 `= 0`）。外部 FlyWithLua 補正パッチは位相遅れおよびワインドアップのため不採用とし、`FJS721_XP12_Trim.lua` は元の状態を維持しています。
- **15°C 超のフラットレーティング非対応**（XP12 `1100` ACF ジェットローダーの制約）。
- **シミュレーション参考用**（滑走路長ベースの V1 計算、非 ISA 巡航、OEI テーブルは非収録）。

---

## ライセンス

MIT License — 本リポジトリ内のオリジナルスクリプト・データ・文書・生成 PDF にのみ適用されます。
