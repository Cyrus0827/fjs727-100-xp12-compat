# B721 Weather • XP12 气象雷达

## 安装与回退

适用于 Windows x64、X-Plane 12.4.4-r2、`_FJS_727_Series_Pro_100_V3.31/727-100.acf`，使用机模自带的 OpenWXR 04c6b85 和原始面板布局。此插件独立于四个 FlyWithLua 脚本。

1. 退出模拟器，备份飞机目录中的 `plugins/OpenWXR/OpenWXR.cfg`。只把 `mode/0/colors/4/rgba = 000000ff` 改成 `mode/0/colors/4/rgba = 00000000`，使 WX 的无回波背景透明。如果原配置不同，请先核对机型和版本。
2. 把压缩包里的 `plugins/B721Weather` 目录复制到**这架飞机**的 `plugins` 下。最终路径为 `plugins/B721Weather/win_x64/B721Weather.xpl`。保留 OpenWXR，不要替换它，也不要把新插件放到全局插件目录。
3. 载入飞机，接通电源、选择 SYS ON、WX 和非零量程。预热约 10 秒后开始采样。调节量程或仰角后，给画面留出一轮刷新时间。可在 XP 的 `Log.txt` 搜索 `[B721Weather]` 核对启用、数据源和首次采样记录。
4. 回退时退出模拟器，移除新增的 `B721Weather` 文件夹并恢复备份配置。此包不含机模、原厂配置、OpenWXR 或 SDK。

## 实测与边界

XP12.4.4-r2、Windows Vulkan/Zink、地面停机、真航向约 270°。原始雷达只显示近处杂波。在测试期间，旧云型接口一度把三层云都报为 1，OpenWXR 的旧天气路径会忽略这些云层。新插件直接按经纬度和波束高度读取 XP12 模拟降水，在原屏幕刻度和地形图层下绘制降水，不写入气象、发动机或飞行参数。

| WX 量程 | 仰角 | 首轮降水率大于 0.01 的采样点 | 机内画面 |
| --- | --- | --- | --- |
| 20 NM | +2.5° | 20 / 1320 | 左前方绿黄回波，近处有地形杂波 |
| 40 NM | +3° | 55 / 1320 | 前方强回波在外侧距离圈内 |
| 80 NM | +3° | 33 / 1320 | 同方向强回波在约半量程处 |

各次采样时刻不同，统计包含矩形网格的边缘点，不能用点数比较雨量。80 NM 下 GAIN 从 1 降到 0.1 时红紫回波减弱，切到 MAP 时新增降水消失。实测通过临时加载器启用同一二进制并用 XP12 API 和座舱截图检查。未验证空中连续转弯、所有故障状态或其他渲染后端。

- 本地模拟降水率经插值、分级显示，颜色未校准为 dBZ。它与地图 NEXRAD 的高度、覆盖和时刻可能不同。采样范围受 XP12 本地天气数据限制。远距离、小雨区及快速转弯时可能漏显或延迟。
- 降水按 44 × 30 网格分批更新，独立于原雷达天线扫描。没有模拟完整的波束宽度、衰减、地形遮蔽、冰相散射或雷达阴影。原来的刻度和地形由 OpenWXR 绘制。地图模式、失电、无量程、回放或 XP 雷达失效时不绘制新增图层。
- 这是模拟飞行的近似显示。请勿用于真实飞行或避险决策。

## English installation and scope

This optional Windows x64 plugin targets the stock B721 V3.31 panel with OpenWXR 04c6b85 in X-Plane 12.4.4-r2. Quit X-Plane. Back up the aircraft's `plugins/OpenWXR/OpenWXR.cfg`. Change only the WX no-return background from `mode/0/colors/4/rgba = 000000ff` to `mode/0/colors/4/rgba = 00000000`. Copy `plugins/B721Weather` into the aircraft's own `plugins` folder. Keep OpenWXR installed. To uninstall, remove the added folder and restore the backup.

Select SYS ON, WX and a nonzero range. Allow about 10 seconds of warm-up plus a sampling cycle. Check `Log.txt` for `[B721Weather]`. The overlay reads local XP precipitation at estimated beam height and respects gain, brightness, range and tilt. Sampling updates independently of the antenna sweep. Coverage depends on local weather availability. The display lacks calibrated reflectivity, full beam and attenuation physics, terrain masking and guaranteed agreement with map NEXRAD. Ground-tested at 20/40/80 NM with a temporary loader using the same binary. In-flight behavior remains unverified. Simulation only.

## Build

Use Zig 0.14.1 and the [X-Plane SDK](https://developer.x-plane.com/sdk/) 4.4 headers and Windows import library unpacked under `sdk`. From the repository root, build to a separate file and copy the result into the plugin directory after testing.

```powershell
zig cc -target x86_64-windows-gnu -std=c11 -O2 -s -Wall -Wextra -Wno-unused-parameter -shared -DIBM=1 -DXPLM200 -DXPLM210 -DXPLM300 -DXPLM301 -DXPLM302 -DXPLM303 -DXPLM400 -DXPLM410 -DXPLM420 -DXPLM430 -DXPLM440 -Isdk/CHeaders/XPLM src/B721Weather/B721Weather.c sdk/Libraries/Win/XPLM_64.lib -lopengl32 -o B721Weather.xpl
```

The [weather query](https://developer.x-plane.com/sdk/XPLMGetWeatherAtLocation/) runs on the main thread. The [legacy weather path](https://github.com/skiselkov/OpenWXR/blob/04c6b85/src/atmo_xp11.c) explains the old EFIS and cloud-type dependencies.
