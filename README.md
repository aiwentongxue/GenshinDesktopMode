# Genshin Desktop Mode

在 Apple Silicon Mac 上运行《原神》iOS 客户端时，为 PlayCover 提供桌面键鼠与手柄适配。国服和国际服使用同一个插件，插件会在加载时核对客户端的运行时结构。

Genshin Desktop Mode is a keyboard, mouse, and controller compatibility plugin for the iOS version of Genshin Impact running through PlayCover on Apple Silicon Macs.

## R46-iven.10

修复《原神》7.3 剧情战场中点击目标地点后角色不移动的问题。单击底部头像切换角色，按住左键拖动地图，松开后单击可通行的地面或目标地点即可前往。

Fixed an issue that prevented characters from moving to a clicked destination on the Genshin Impact 7.3 story battle map. Click a portrait to switch characters. Hold the left mouse button to pan the map, then release and click open ground or the objective to move there.

[下载最新 Basic 版](https://github.com/aiwentongxue/GenshinDesktopMode/releases/latest)

## R46-iven.9

修复《原神》7.3 图鉴首页无法正常拖动或点击分类的问题。按住鼠标左键左右拖动，松手后图鉴自动停靠，单击分类即可进入。修复拖动成就列表、角色头像列表或图鉴时，松开左键会误选指针下方条目的问题。

Restored dragging and category selection on the Archive home screen in Genshin Impact 7.3. Hold the left mouse button and drag horizontally. Release to let the carousel snap into place, then click a category to open it. Fixed accidental selections when releasing the mouse after dragging through Achievements, the character portrait list, or the Archive.

[下载本分支的 R46-iven.9 Basic 版](https://github.com/aiwentongxue/GenshinDesktopMode/releases/tag/R46-iven.9)

## R46-iven.8

修复影域射击中松开左键后仍会连射的问题。按住右键瞄准时，轻点左键只发射一发。长按左键可以连射，松开左键后立即停火并保持瞄准。

Fixed an issue that caused the Traveler to keep firing after you released the left mouse button while aiming. Hold the right mouse button to aim. Tap the left button for one shot, or hold it for continuous fire. Release the left button to stop firing while staying on target.

[下载本分支的 R46-iven.8 Basic 版](https://github.com/aiwentongxue/GenshinDesktopMode/releases/tag/R46-iven.8)

## R46-iven.7

展开角色列表后，点击列表右侧的空白处或角色模型可收起列表，回到当前角色的属性页。

With the character list open, click the character model or an empty area to the right of the list to return to the selected character’s Attributes page.

[下载本分支的 R46-iven.7 Basic 版](https://github.com/aiwentongxue/GenshinDesktopMode/releases/tag/R46-iven.7)

## R46-iven.6

修复「详寻殊异之理」挑战场景中鼠标左键无法选中差异点的问题。可以在左右任一画面点击，移动镜头后也能继续选择。帮助、暂停和退出按钮仍使用桌面鼠标操作。

Fixes unresponsive left clicks in the split-screen spot-the-difference challenge. Click a difference in either view, including after moving the camera. Help, pause and exit retain their usual mouse controls.

[下载本分支的 R46-iven.6 Basic 版](https://github.com/aiwentongxue/GenshinDesktopMode/releases/tag/R46-iven.6)

## R46-iven.5

同步 Paimonia 0.3.3 内置键鼠插件的原神 7.3 适配，并保留 7.2 运行时配置。插件现在可识别国服与国际服 7.3.0 的桌面输入、控制器和系统菜单布局；同时包含地图空白处单击新建标记、拖动平滑与松手惯性的键鼠更新。

This update syncs the Genshin 7.3 adaptation from the desktop plugin bundled with Paimonia 0.3.3 while keeping the 7.2 runtime profiles. It recognizes the desktop input, controller and system-menu layouts of both 7.3.0 clients and includes the map pin, smoother drag and inertia updates.

本仓库继续提供独立 Basic 构建，不包含 Paimonia 启动器专用的画质菜单、附加效果和登录页版本标识。

This repository continues to provide the standalone Basic build without Paimonia's launcher-only graphics menu, extra effects and login-label customization.

[下载本分支的 R46-iven.5 Basic 版](https://github.com/aiwentongxue/GenshinDesktopMode/releases/tag/R46-iven.5)

## R46-iven.4

修复圣遗物合成、武器强化和圣遗物强化的素材多选。用鼠标左键按住一件素材，再拖过其他素材，可连续选中。

Restores hold-and-drag selection in the Mystic Offering, Weapon Enhancement, and Artifact Enhancement material lists.

[下载本分支的 R46-iven.4 Basic 版](https://github.com/aiwentongxue/GenshinDesktopMode/releases/tag/R46-iven.4)

## R46-iven.3

- DualSense 有线使用白色 PlayStation 键标，蓝牙使用黑底彩色键标。肩键和扳机显示 L1、R1、L2、R2。
- 修复尘歌壶布置模式的鼠标选择和镜头拖动，恢复镜头平移的 W、A、S、D 提示。
- 左键漏收松开时会自动结束，切换窗口或输入设备时清除旧的按住状态。

- DualSense prompts use white PlayStation glyphs over USB and colored glyphs on dark backgrounds over Bluetooth, including L1, R1, L2 and R2.
- Restores mouse selection, camera dragging and the W/A/S/D camera movement labels in the Serenitea Pot editor.
- A missed left-button release ends the press automatically. Focus loss and input-device changes clear held presses.

[下载本分支的 R46-iven.3 Basic 版](https://github.com/aiwentongxue/GenshinDesktopMode/releases/tag/R46-iven.3)

## R46-iven.2

修复标题页自由光标移动后点击仍停留在旧位置的问题。鼠标按下和松开各自使用 AppKit 记录的位置，打开原生菜单、弹窗或账号页时仍由系统处理点击。

Free-cursor clicks on the title screen now use the position recorded by AppKit for each press and release. Native menus, dialogs, and account sheets retain their normal click handling.

[下载本分支的 R46-iven.2 Basic 版](https://github.com/aiwentongxue/GenshinDesktopMode/releases/tag/R46-iven.2)

## R46-iven.1

登录和游戏菜单由 macOS 绘制金色光标，原生菜单及弹窗接管系统指针。登录页左下角的电源按钮可确认退出游戏。按 M 打开地图，快速拖动后松手可沿拖动方向滑行，再次按下可打断滑行。切换输入设备时，松开之前已按住的鼠标键即可开始新的点击。

The fork uses a native gold pointer, yields to macOS menus and panels, and adds momentum to fast map drags. The title screen power button opens a native quit confirmation. New presses interrupt a coast. Mouse buttons held across an input-device switch must be released before the next click.

[下载本分支的 R46-iven.1 Basic 版](https://github.com/aiwentongxue/GenshinDesktopMode/releases/tag/R46-iven.1)

## R46

- 手柄类型和按键绑定由游戏识别。Xbox Series X 和 DualSense 可使用原生布局查看、修改按键，切换角色、交互和确认、取消也使用该布局。部分 DualSense 连接会显示游戏分配的 Xbox 键名。
- 鼠标拖动地图时，金色光标与地标同步移动。鼠标单击或触控板轻点地图空白处可以新建标记。
- 切换账号时由账号弹窗独占鼠标点击，返回标题页后可看到云层、门、「点击进入」和两侧按钮。
- 游戏使用系统默认的绘图缓冲设置。手柄热切换期间在主线程查询游戏界面。
- 国服和国际服使用同一份插件，已核对两个 7.2 和两个 7.3 客户端的运行时结构。

[下载 R46](https://github.com/cnSniperMike/GenshinDesktopMode/releases/tag/R46)。需要完整手柄震动时，请选择 `GenshinDesktopMode_R46.dylib`。基础版文件名带有 `_Basic`。

## 构建和使用

需要 Apple Silicon Mac、Xcode 和支持 Mac Catalyst 的 macOS SDK。

```sh
zsh build_genshin.sh
zsh test.sh
```

默认构建生成 `.build/GenshinDesktopMode_R46_Basic.dylib`，并校验签名。退出游戏后，把这个文件导入已有的 PlayCover 插件加载入口。每个客户端只加载一个版本的桌面模式插件。

默认构建不需要游戏文件。依赖原版动作资源的震动播放和对应的震动设置桥接在默认构建中停用。如果你已有与本版本 SHA-256 匹配、并且有权在本机使用的资源包，可指定其本地路径后构建。

```sh
GDM_MOTION_PACK=/path/to/genshin-native-motion.pck zsh build_genshin.sh
```

指定资源包后，完整构建生成 `.build/GenshinDesktopMode_R46.dylib`。

`test.sh` 运行不依赖游戏安装的测试。`tests/` 也保留了需要本地客户端或 macOS 界面环境的核对程序。

## 许可证

本项目整体采用 [GNU General Public License v3.0 only](LICENSE)（SPDX 标识为 `GPL-3.0-only`）。

已按 MIT 许可发布的早期代码仍可按原许可使用。随本项目保留的原版权与许可声明见 [NOTICES](NOTICES)。

## 致谢

DualSense 蓝牙触觉协议实现参考了 Sdore 的 [SAxense](https://github.com/egormanga/SAxense) 研究。感谢 PlayCover 项目提供运行环境。

本项目是独立兼容性插件。游戏、图标商标和原版资源的权利归各自权利人。仓库提供插件源码和从源码构建的方式。
