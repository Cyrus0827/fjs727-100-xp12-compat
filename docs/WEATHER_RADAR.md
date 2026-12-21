# B721 Weather • XP12 气象雷达

Windows x64，X-Plane 12.4.4-r2，FlyJSim 727-100 V3.31，原始 2048 像素面板。仅用于模拟飞行。

## 同步模式安装

1. 退出 XP。备份飞机目录下的整个 `plugins/OpenWXR` 和旧版 `plugins/B721Weather`。确认已安装 [OpenWXR v0.2 预发布版](https://github.com/skiselkov/OpenWXR/releases/tag/v0.2) 的 Windows 二进制及匹配的着色器数据，保留飞机自带的配置和 OpenGPWS。本包不含上游插件、SDK 或机模文件。
2. 将发布包内 `plugins/B721Weather` 复制到飞机的 `plugins` 目录中。应有 `plugins/B721Weather/win_x64/B721Weather.xpl`。它独立于四个 FlyWithLua 脚本，不要装在 XP 全局插件目录。
3. 在测试所用的 Vulkan/Zink 环境，v0.2 原生着色器不能正常显示地形。将 `optional/OpenWXR-v0.2-B721` 内的两个自编 SPIR-V 文件放到飞机的 `plugins/OpenWXR/data/bin` 覆盖同名文件。保留原版 OpenWXR.xpl。
4. 在解压目录中用 PowerShell 运行下列命令，把路径换成飞机目录。工具只接受已验证的原始配置或上一版透明背景配置、匹配的 Windows v0.2 和本版插件。它会在配置旁生成 `OpenWXR.cfg.before-shared-scan`，可先加 `-WhatIf` 预览。

```powershell
.\optional\OpenWXR-v0.2-B721\Enable-SharedScan.ps1 -Aircraft 'D:\X-Plane 12\Aircraft\_FJS_727_Series_Pro_100_V3.31'
```

5. 重新载入飞机，接通电源，选择 SYS ON、WX 和非零量程。预热约 10 秒。检查 XP 根目录的 `Log.txt`，应有 `OpenWXR (1a446e8)`、`[B721Weather] Shared WX configured` 和扫描统计。换量程或切模式时从天线中位重新扫描，完整覆盖通常需要约 9 秒。
6. 回退时退出 XP，恢复整个 OpenWXR 目录及原有 B721Weather 版本。若只需退回单独扫描，恢复上一版 WX 背景透明配置即可。同步模式已关闭原独立显示的回波颜色，仅保留其控制、刻度和文字。**禁用 B721Weather 前请恢复配置，否则只会剩下刻度。**

## 工作原理及实测

- [OpenWXR v0.2 接口](https://github.com/skiselkov/OpenWXR/blob/v0.2/api/openwxr/xplane_api.h) 提供雷达实例管理。适配器创建自己的显示实例，WX 使用 6° 垂直波束，MAP 使用 30° 垂直波束并关闭降水。两个模式切换时清屏。原独立实例仍负责面板标注及地形服务初始化，其回波透明。
- 主线程沿天线运动方向提前查询 XP12 不同高度的降水，首扫前先准备两侧数据。扫描线程只读取已完成的剖面。降水通过 [大气采样接口](https://github.com/skiselkov/OpenWXR/blob/v0.2/src/atmo.h) 送入 [OpenWXR 的扫描计算](https://github.com/skiselkov/OpenWXR/blob/v0.2/src/wxr.c)，由同一条扫描线合并地形与降水。仅在已验证的 1a446e8 上启用，其他版本的内部接口可能不同。
- XP12.4.4-r2、Vulkan/Zink、PLCH 地面停机。重载飞机后确认两个插件自动加载。临时提高第二层模拟云量，结束后恢复，保留原天气变化模式。下表为正式插件日志各量程的连续窗口，各次天气不同。

| WX 量程、仰角 | 扫描线 | 有降水的线 | 换向 | 跳线 | 机械方位与波束方位的最大差值 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 20 NM，+1.5° | 512 | 124 | 4 | 0 | 0.01960° |
| 80 NM，+2.5° | 512 | 227 | 4 | 0 | 0.03415° |

两个窗口的扫描线都有可用采样。上表最后一列比较同一次回调内的机械角和考虑横滚后的波束角，不能当成两层画面的时间差。相位同步来自两者共用扫描线。80 NM 连续抓取 25 帧，并实测 MAP 地形及切回 WX 后清屏。

## 限制和旧版兼容

- 降水按模拟降水率分级，未校准 dBZ。位置天气的可用范围、采样密度及预取时间影响细小雨区和快速转弯时的精度。若主线程严重卡顿，可能没有及时取到某些方向的天气数据。旧回波保留到重扫。没有完整模拟雷达阴影、降水衰减、地形遮蔽或冰相散射。地图 NEXRAD 可与机载显示不同。
- 自编着色器只适用于原厂面板，在亮度参数不可用或为零时采用 0.8 强度，BRT 可能无法完全跟随。未复现原拖影效果，未验证独立弹窗、其他渲染后端、空中连续转弯、所有故障状态。不要在飞行中单独卸载依赖插件。
- 原机 OpenWXR 04c6b85 可沿用独立扫描模式。保留原始回波色，只将 WX 背景 `mode/0/colors/4/rgba = 000000ff` 改为 `mode/0/colors/4/rgba = 00000000`。不要运行同步工具。此模式约 6 秒单程，地形与降水相位可能漂移。

## English installation and scope

For the original B721 panel on Windows x64, exit XP and back up both aircraft plugin folders. Install OpenWXR v0.2 (1a446e8) separately with the aircraft's own configuration and OpenGPWS. Copy the included B721Weather folder to the aircraft's plugins folder. For the tested Vulkan/Zink panel, copy the two optional SPIR-V files to the aircraft's `plugins/OpenWXR/data/bin`. Run the PowerShell command above from the extracted package with the actual aircraft path. The helper accepts the tested Windows binaries and stock or previously corrected configuration. It saves a backup before making both standalone echo palettes transparent. Restore the backup before disabling B721 Weather or the instrument can lose its echoes.

The shared instance submits precipitation on the same OpenWXR ray that computes terrain. The simulator thread prepares profiles in advance. The radar worker reads completed data only. MAP suppresses precipitation. After aircraft reload, two 512-ray ground tests at 20 and 80 NM recorded no skipped lines. Mechanical azimuth and roll-projected beam azimuth differ slightly. The two returns share a row in the radar texture. The legacy transparent-background-only setup still uses independent sweeps.

Local precipitation is approximate and not calibrated in dBZ. Fast turns, stalls, local weather coverage and coarse sampling can affect the picture. Full attenuation, masking, shadowing, ice scattering, debug windows and in-flight verification are outside this test. The optional panel shaders use 0.8 intensity when the brightness input is zero or unavailable. Simulation only.

## Build

Build the optional shaders with glslang 16.7.0 from the repository root.

```powershell
glslang -G -o optional/OpenWXR-v0.2-B721/smear.vert.spv src/B721Weather/B721Arc.vert
glslang -G -o optional/OpenWXR-v0.2-B721/smear.frag.spv src/B721Weather/B721Arc.frag
```


Use Zig 0.14.1 and the [X-Plane SDK](https://developer.x-plane.com/sdk/) 4.4 headers and Windows import library unpacked under `sdk`. From the repository root, build to a separate file and copy the result into the plugin directory after testing.

```powershell
zig cc -target x86_64-windows-gnu -std=c11 -O2 -s -Wall -Wextra -Wno-unused-parameter -shared -DIBM=1 -DXPLM200 -DXPLM210 -DXPLM300 -DXPLM301 -DXPLM302 -DXPLM303 -DXPLM400 -DXPLM410 -DXPLM420 -DXPLM430 -DXPLM440 -Isdk/CHeaders/XPLM src/B721Weather/B721Weather.c sdk/Libraries/Win/XPLM_64.lib -lopengl32 -o B721Weather.xpl
```

The [weather query](https://developer.x-plane.com/sdk/XPLMGetWeatherAtLocation/) runs on the main thread. The [legacy weather path](https://github.com/skiselkov/OpenWXR/blob/04c6b85/src/atmo_xp11.c) explains the old EFIS and cloud-type dependencies.
