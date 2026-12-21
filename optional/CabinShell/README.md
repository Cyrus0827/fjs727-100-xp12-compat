# B721 Cabin Shell · 客舱外壳

FlyJSim 727-100 V3.31 for XP12. This optional generator reads your licensed local copy. It adds rounded window openings, glazing, window reveals, a matte shell, a flat deck and two closed end walls. It preserves the ACF, the existing wiper animation and the aft stair animation. It does not add seats, operating doors, night lighting or a walk-through passage to the cockpit.

脚本识别原厂亮灯贴图的窗位，在机身网格上真实开孔。左侧 37 扇，右侧 31 扇，保留右侧服务门旁无窗区。客舱长度约 20.52 米，后墙位于最后一排舷窗与二发进气道之间。前后墙均为固定封板。客舱内表面使用原有内饰贴图的哑光区域。玻璃和外漆保留光学效果。没有改写飞行模型、贴图或 SASL。

## Install and restore · 安装与还原

Run with Node.js 20+ from this folder. Use a dedicated backup directory outside the simulator and repository. Close the aircraft before making file changes, then load it again to see the result. Keep the backup private, including everything in the generated original and built folders.

在本目录使用 PowerShell 运行。请先切换到其他机型或退出模拟器。下列两个示例路径需要对应本机安装和专用备份目录。首次安装会保存五个 OBJ 的原件和校验值。还原时使用同一个备份目录。

```powershell
$aircraft = 'D:\X-Plane 12\Aircraft\_FJS_727_Series_Pro_100_V3.31'
$backup = 'D:\X-Plane_Backups\B721-CabinShell'
node .\cabin.cjs install $aircraft $backup
node .\cabin.cjs check $aircraft $backup
```

To remove the patch, use the same paths. 如需还原，执行以下命令。

```powershell
node .\cabin.cjs restore $aircraft $backup
```

The generator checks hashes before writing. It accepts the stock or wiper-corrected forward fuselage. If another modification has changed the files, investigate the mismatch before proceeding. Back up before using an aircraft updater. Running `build` on an unmodified installation produces a private preview set without replacing live files.

## Verification and limits · 验证与限制

- XP12.4.4-r2, United livery, daylight, parked. Verified the view through the glazing from both sides of the shell, the floor and both end walls. The deck has no mirror image of the windows. Sunlight can cast bright patches. A thin bright edge can still appear at the forward wall from a distance.
- Automatic checks cover 76,908 samples around the window openings and frame edges, the floor envelope, index bounds, animation commands and the original ACF digest. The five generated objects add 38,635 triangles in total. Installation and restoration were tested on a private copy.
- The generator uses the stock window pattern for all liveries. Custom paint over windows can be interrupted. This is visible as a potential mismatch in the rear window band of one custom paint scheme. Other liveries and night conditions were not flight-tested.
- 地板与墙板均未添加碰撞限制，移动视角仍可穿过。旧版贴图中的窗灯效果会随开孔变化。尚未模拟客舱照明。远看前墙上沿可能出现细亮边。仅在 United 涂装、白天地面状态完成实机视角验证。
