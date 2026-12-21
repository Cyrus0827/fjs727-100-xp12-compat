# B721 Weather • XP12 气象雷达

## 安装与回退

适用于 Windows x64、X-Plane 12.4.4-r2、`_FJS_727_Series_Pro_100_V3.31/727-100.acf`，使用原始面板布局。已测试机模自带的 OpenWXR 04c6b85 和 v0.2 预发布版。此插件独立于四个 FlyWithLua 脚本。

1. 退出模拟器，备份飞机目录中的 `plugins/OpenWXR/OpenWXR.cfg`。只把 `mode/0/colors/4/rgba = 000000ff` 改成 `mode/0/colors/4/rgba = 00000000`，使 WX 的无回波背景透明。如果原配置不同，请先核对机型和版本。
2. 把压缩包里的 `plugins/B721Weather` 目录复制到**这架飞机**的 `plugins` 下。最终路径为 `plugins/B721Weather/win_x64/B721Weather.xpl`。保留 OpenWXR，不要替换它，也不要把新插件放到全局插件目录。
3. 载入飞机，接通电源、选择 SYS ON、WX 和非零量程。预热约 10 秒后开始采样。调节量程或仰角后，给画面留出一轮刷新时间。可在 XP 的 `Log.txt` 搜索 `[B721Weather]` 核对启用、数据源和首次采样记录。
4. 回退时退出模拟器，移除新增的 `B721Weather` 文件夹并恢复备份配置。此包不含机模、原厂配置、OpenWXR 或 SDK。

## OpenWXR v0.2 可选兼容文件

机模自带的 04c6b85 可继续使用。以下步骤仅适用于 [v0.2 预发布版](https://github.com/skiselkov/OpenWXR/releases/tag/v0.2)（1a446e8）、原厂 B721 面板、Windows Vulkan/Zink。上游文件不在补丁内。

1. 关闭 XP，单独备份整份飞机目录下的 `plugins/OpenWXR`。保留机模自己的 OpenWXR.cfg 和上文的透明背景设置。若选择升级，从上游 v0.2 获取 Windows 版及其匹配的数据文件，本次测试机器原有的 data/bin 与上游包内容一致。不要直接用其他机型的配置覆盖。
2. 若日志显示已加载 1a446e8，能看到刻度和降水，低仰角 MAP 却无地形，可将 `optional/OpenWXR-v0.2-B721/` 内两个自编的 SPIR-V 文件复制到飞机的 `plugins/OpenWXR/data/bin/` 覆盖同名文件。不要覆盖 OpenWXR.xpl。回退时退出 XP 并恢复完整备份。
3. 这两个文件仅处理 OpenWXR 输出的回波纹理。顶点着色器在投影或顶点输入不可用时按原始 2048 像素面板和 180° 扇面定位。片元着色器限制绘制宽度并保留透明度。亮度参数不可用或为零时采用 0.8 固定系数，地形亮度可能无法完全跟随 BRT。没有复现原着色器的拖影效果。独立弹窗、修改过的面板和其他飞机不适用。
4. 验证时重载飞机，确认 XP 自动加载 B721 Weather 和 OpenWXR 1a446e8。换用这两个着色器后单独重载了 OpenWXR。地面实测 WX 80 NM +2.5° 和 20 NM +1.5° 均同时显示近地杂波和降水。MAP 20 NM −3° 显示地形，降水层关闭。80 NM +2.5°、增益 AUTO 下连续抓取 13 帧，首次扫描 6.109 秒，反扫 6.023 秒。地形来自 OpenWXR，降水来自 B721 Weather，二者扫描相位相互独立。天气、视角和仰角不同，实际回波会变化。

### Optional OpenWXR v0.2 panel shaders

Keep the original OpenWXR if it works. For the upstream Windows v0.2 prerelease (1a446e8) on the stock B721 2048 px panel only, these optional shaders address missing terrain on the tested Vulkan/Zink setup. Exit XP and back up the aircraft's entire OpenWXR folder. Keep the aircraft-specific configuration, including the WX transparency edit. Copy both files from `optional/OpenWXR-v0.2-B721/` to the aircraft's `plugins/OpenWXR/data/bin/`. Restore the full backup to uninstall. The archive omits upstream binaries and data.

The vertex fallback reconstructs a 180° panel arc. The fragment stage retains the return texture's alpha and uses 0.8 intensity when the brightness input is unavailable or zero. Terrain may not track the brightness knob fully. The original smear effect and standalone debug window are outside the scope of this fix. Aircraft reload verified automatic plugin loading. After re-enabling OpenWXR with both shaders, WX showed terrain and precipitation together at 20 and 80 NM. MAP showed terrain at 20 NM. The 80 NM sweep took 6.109 seconds out and 6.023 back. Static ground tests only.

Build the two optional files with glslang 16.7.0 from the repository root. The OpenGL target matters.

```powershell
glslang -G -o optional/OpenWXR-v0.2-B721/smear.vert.spv src/B721Weather/B721Arc.vert
glslang -G -o optional/OpenWXR-v0.2-B721/smear.frag.spv src/B721Weather/B721Arc.frag
```

## 初版 OpenWXR 04c6b85 扫描实测

使用 04c6b85 时保留原机的 OpenWXR 和现有透明背景配置。已安装上版的用户只需在退出 XP 后更新本插件二进制。

以本机 OpenWXR.cfg 的 WX 配置为基准，左右各 90°，单程目标 6 秒。每个单程分成 48 个角度区间，每个方向采样 32 个距离点，在相邻方向之间插值。只有扫到的区域才更新，回程保留上一次结果直至重扫。改变增益与仰角后由后续扫描刷新，仰角变化限速 5°/秒。切换量程后清屏从左重扫。暂停时扫描停止。没有另画一条亮线。

XP12.4.4-r2 地面实测，仰角 +5.5°、增益 AUTO。80 NM 首轮去程 6.164 秒，回程 6.020 秒。连续 13 帧面板抓图显示回波从左到右出现，随后画面变化从右向左移动。切回 160 NM 后测得 6.062 秒和 5.992 秒。首轮时间含采样准备，低帧率或天气查询耗时过长时会减慢。

## 上一版的降水显示测试（历史数据）

XP12.4.4-r2、Windows Vulkan/Zink、地面停机、真航向约 270°。原始雷达只显示近处杂波。在测试期间，旧云型接口一度把三层云都报为 1，OpenWXR 的旧天气路径会忽略这些云层。新插件直接按经纬度和波束高度读取 XP12 模拟降水，在原屏幕刻度和地形图层下绘制降水，不写入气象、发动机或飞行参数。

| WX 量程 | 仰角 | 首轮降水率大于 0.01 的采样点 | 机内画面 |
| --- | --- | --- | --- |
| 20 NM | +2.5° | 20 / 1320 | 左前方绿黄回波，近处有地形杂波 |
| 40 NM | +3° | 55 / 1320 | 前方强回波在外侧距离圈内 |
| 80 NM | +3° | 33 / 1320 | 同方向强回波在约半量程处 |

各次采样时刻不同，统计包含矩形网格的边缘点，不能用点数比较雨量。80 NM 下 GAIN 从 1 降到 0.1 时红紫回波减弱，切到 MAP 时新增降水消失。实测通过临时加载器启用同一二进制并用 XP12 API 和座舱截图检查。未验证空中连续转弯、所有故障状态或其他渲染后端。

- 本地模拟降水率经插值、分级显示，颜色未校准为 dBZ。它与地图 NEXRAD 的高度、覆盖和时刻可能不同。采样范围受 XP12 本地天气数据限制。远距离、小雨区及快速转弯时可能漏显或延迟。
- 新版本的降水扫描与 OpenWXR 地形扫描使用独立时钟，无法保证相位同步。飞机转弯时，已显示的回波会保留至下一次扫过。没有模拟完整的波束宽度、衰减、地形遮蔽、冰相散射或雷达阴影。原来的刻度和地形由 OpenWXR 绘制。地图模式、失电、无量程、回放或 XP 雷达失效时不绘制新增图层。
- 这是模拟飞行的近似显示。请勿用于真实飞行或避险决策。

## English installation and scope

This optional Windows x64 plugin targets the stock B721 V3.31 panel with OpenWXR 04c6b85 or v0.2 in X-Plane 12.4.4-r2. Quit X-Plane. Back up the aircraft's `plugins/OpenWXR/OpenWXR.cfg`. Change only the WX no-return background from `mode/0/colors/4/rgba = 000000ff` to `mode/0/colors/4/rgba = 00000000`. Copy `plugins/B721Weather` into the aircraft's own `plugins` folder. Keep OpenWXR installed. To uninstall, remove the added folder and restore the backup.

Select SYS ON, WX and a nonzero range. Allow about 10 seconds of warm-up plus a sampling cycle. Check `Log.txt` for `[B721Weather]`. The overlay reads local XP precipitation at estimated beam height and respects gain, brightness, range and tilt. The WX layer refreshes only the sector crossed by a simulated antenna. It scans ±90° in alternating directions with a six-second target per pass. Old returns persist until rescanned. Range changes clear the stored picture. The independently timed sweep may differ in phase from the OpenWXR terrain layer. Coverage depends on local weather availability. The display lacks calibrated reflectivity, full beam and attenuation physics, terrain masking and guaranteed agreement with map NEXRAD. The earlier 04c6b85 ground tests used a temporary loader at 80 and 160 NM. The 80 NM pass times were 6.164 and 6.020 seconds. Earlier measurements at 20/40/80 NM above are historical. In-flight behavior remains unverified. Simulation only.

## Build

Use Zig 0.14.1 and the [X-Plane SDK](https://developer.x-plane.com/sdk/) 4.4 headers and Windows import library unpacked under `sdk`. From the repository root, build to a separate file and copy the result into the plugin directory after testing.

```powershell
zig cc -target x86_64-windows-gnu -std=c11 -O2 -s -Wall -Wextra -Wno-unused-parameter -shared -DIBM=1 -DXPLM200 -DXPLM210 -DXPLM300 -DXPLM301 -DXPLM302 -DXPLM303 -DXPLM400 -DXPLM410 -DXPLM420 -DXPLM430 -DXPLM440 -Isdk/CHeaders/XPLM src/B721Weather/B721Weather.c sdk/Libraries/Win/XPLM_64.lib -lopengl32 -o B721Weather.xpl
```

The [weather query](https://developer.x-plane.com/sdk/XPLMGetWeatherAtLocation/) runs on the main thread. The [legacy weather path](https://github.com/skiselkov/OpenWXR/blob/04c6b85/src/atmo_xp11.c) explains the old EFIS and cloud-type dependencies.
