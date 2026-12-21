# FlyJSim 波音 727-100 V3.31 — X-Plane 12 兼容脚本与性能手册

[English](README.md) | **简体中文** | [Deutsch](README.de.md) | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md) | [日本語](README.ja.md) | [한국어](README.ko.md)

> **面向 FlyJSim 727-100 V3.31 (`B721`) 在 X-Plane 12 中的非官方社区兼容脚本、实飞性能手册、驾驶舱速查卡与技术差距分析。**  
> **仅用于模拟飞行，与 FlyJSim 及 Laminar Research 无关。**  
> 本仓库**不分发**任何原厂受版权保护的 `.acf`、`.afl`、`.obj`、纹理、音频或加密 SASL 模块。

---

## 目录结构

可选安装 [客舱外壳与哑光地板](optional/CabinShell/README.md)。脚本在本机生成 68 个舷窗开孔、玻璃和前后封墙，保留原 ACF。安装及回退均需要保管好本机备份。

| 路径 | 说明 |
| :--- | :--- |
| `scripts/FJS721_XP12_Trim.lua` | SASL 舵面覆盖下的平尾配平同步，以及 XP12 1100 加载器发动机缺省值修正（高度调度 `acf_throtmax_FWD`、四点 JT8D-9 TSFC、怠速油流）。 |
| [地面起动实测与限制](docs/GROUND_START.md) | 三台发动机逐台起动的实测时间、复位条件及单发静推与手册第 2 页的差异。 |
| `scripts/FJS721_XP12_AP.lua` | `FJS721/AP/*` 下 11 个可绑定的 SP-50 自动驾驶命令。 |
| `scripts/FJS721_XP12_Gauges.lua` | 低油流区间（`< 1,350 lb/h`）燃油流量指针显示补偿（仅影响指针，不改油箱与发动机）。 |
| [`scripts/FJS721_XP12_Oil.lua`](docs/OIL_INDICATION.md) | 可选。地面起动时保持滑油低压灯亮至慢车稳定，再由原厂油压逻辑控制。已实测一发正常起动与中断起动。 |
| [B721 气象雷达](docs/WEATHER_RADAR.md) | 可选的 Windows x64 雷达插件。OpenWXR v0.2 支持地形与降水共用扫描线，详见安装和回退说明。 |
| `docs/FJS727-100_XP12_Performance_Manual_EN.pdf` | 15 页 A5 竖版纯数据性能手册（纯英文，红色页脚 `FOR FLIGHT SIMULATION ONLY`）。 |
| `docs/FJS727-100_XP12_Performance_Manual_ZH.pdf` | 15 页 A5 竖版纯数据性能手册（纯中文，红色页脚 `仅用于模拟飞行`）。 |
| `docs/FJS727-100_XP12_Bug_Cards_EN.pdf` | 3 页 A5 可打印驾驶舱手填性能卡（起飞与爬升 / 巡航 / 着陆，英文）。 |
| `docs/FJS727-100_XP12_Bug_Cards_ZH.pdf` | 3 页 A5 可打印驾驶舱手填性能卡（中文）。 |
| `docs/GAP_ANALYSIS_ZH.md` | 完整技术现状、与真机 727-100 / JT8D-9 偏差分析、Round 6 `Mcrit=0.900` 实测与 Round 7 SP-50 配平微摆验收报告。 |
| `data/FJS727-100_XP12_Performance_Data.json` | 完整 Round 6 稳态实飞数据集（低空 `56` + 高空 `290` + `Mmax` `23` + 静态起飞 `72` + 爬升 `63`）。 |
| `data/csv/*.csv` | CSV 格式导出的全部性能表。 |

---

## 安装方法

1. 确认已合法拥有 **FlyJSim 727 Series Pro V3.31**（`_FJS_727_Series_Pro_100_V3.31/727-100.acf`），并在 X-Plane 12 中安装了 **FlyWithLua**。
2. 将 `scripts/` 下的四个 Lua 脚本复制到：
   ```text
   <X-Plane 12>/Resources/plugins/FlyWithLua/Scripts/
   ```
3. 所有脚本均严格校验 `PLANE_ICAO == "B721"` 及目录名 `_fjs_727_series_pro_100_v3.31`，不会影响其他机型。

---

## 已知限制

- **最大稳态平飞马赫数**：即使将翼型 `Mcrit` 调至 `0.900`，实测极速仍为 `Mmax = 0.877–0.878`（`FL290–FL310 @ 100k lb`），受加密 SASL 强制的 `acf_fuse_cd = 0.065` 阻力约束。
- **高空 SP-50 `ALT HOLD` 微摆**：加密 SASL 内置 SP-50 自动驾驶在高空会出现约 `1.1 Hz`、`±0.030` 的 `elevator_trim` 极限环（`avgQ ≈ 0.17–0.20 °/s`，升降舵全程 `= 0`）。已实测两版外挂 FlyWithLua 阻尼补丁（一阶低通 / 死区+斜率限幅），均因相位滞后或积分饱和跳变而未通过验收，因此 `FJS721_XP12_Trim.lua` 保持原始干净版本。详见 `docs/GAP_ANALYSIS_ZH.md`。
- **无 >15°C 高温平推**（受 XP12 `1100` ACF 喷气加载器限制）。
- **性能手册仅用于模拟飞行参考**（不含跑道长度/越障 V1 计算、非 ISA 巡航与单发漂降表）。

---

## 开源协议

MIT License — 仅适用于本仓库中的原创脚本、数据、文档与生成的 PDF。Boeing、FlyJSim、Laminar Research 商标及原机资产归各自权利人所有。
