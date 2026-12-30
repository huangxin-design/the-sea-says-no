[← 大海拒收 · 雷潮](README.md)　·　[English home](README.en.md)　·　[制作档案](https://huangxin-design.github.io/the-sea-says-no/files.html)

# 创作分工　/　Credits

## 作者　[huangxin-design](https://github.com/huangxin-design)

- **创意和主题**　提出电子垃圾污染海洋、怪物从废电器中诞生的设定。决定把回收件数、救出的动物和停泵结果放进通关回执。
- **视觉方向**　选择废港第一人称构图，要求保留工业硬表面、油墨轮廓、旧漆和磨损。持续指出枪体、瞄具、材质、弹着和界面可读性的问题。
- **玩法决策**　确定两把随身武器的取舍、克制和词条、不同枪型的射击与换弹反馈。推动盾手守护、治疗支援、蜘蛛近身自爆、狙击换位、三阶段寄居蟹与幼蟹协同。
- **试玩与取舍**　亲自试玩，提供直接反馈和实机录像。以普通玩家约三到五分钟为首关设计目标。当前 R6.1 的实际通关时间仍取决于个人路线和操作。

## AI 辅助和工具

| 环节 | 实际使用 | 可核查内容 |
| --- | --- | --- |
| 资产初模 | Tripo H3.5 依据原创文字生成 25 件带材质的 GLB。19 件机体、装备和部件加上 6 件前港道具。 | [原始提示词和哈希](docs/provenance.json) · [原始 GLB 所在包](https://huangxin-design.github.io/the-sea-says-no/files.html#assets) |
| 概念和插画 | AI 辅助制作风格探索、封面和卷宗插画，作者选择方向并提出修改要求。 | [视觉参考](docs/gallery/reference.jpg) · [污染卷宗](docs/gallery/pollution.jpg) · [回收员](docs/gallery/agent.jpg) |
| Blender 和材质 | AI 协助编写 Python 和制作脚本，执行资产适配、减面、遮蔽采样、贴图加工、部件装配以及离线渲染。 | [加工脚本](game/SourceArt/Workbench) · [流程对照](workshop/surface.md) |
| Unreal Engine | Codex 参与设计细化、UE C++ 实现、界面、战斗、地图、数据和测试工具。作者负责方向与试玩判断。 | [玩法实现](game/Source/Dock07Run) · [独立检查](game/Tests) |
| 音频 | Sound 辅助生成虚构港务广播和部分原创声效。项目使用剪辑、合成、分层和响度调整组合枪械、环境与受击声音。 | [原始片段与时间位置](docs/sound/tracks.json) · [声音逻辑](game/Source/Dock07Run/DockAudio.cpp) |
| 展示 | AI 协助实机剪辑、字幕、静帧整理、建模记录关联、网页展台与发布核验。 | [原片帧号](docs/film/frames.csv) · [剪辑点](docs/film/cuts.csv) · [展示代码](tools/studio/viewer.src.js) |

## 看画面时如何区分

1. **实机**　60 秒成片、动态预览和 22 张截图都取自作者提供的 v0.5.6 游戏录像，保留原始 HUD。成片经过剪辑、压制并添加可选字幕。
2. **制作过程**　地图剖面、枪械拆解、白模与材质图来自工程资产离线生成。网页 GLB 会压缩贴图、转换法线方向，并把展示用的拆解位移写入节点。
3. **概念和评审**　封面、任务卷宗、概念参考和过往设计板用来展示方案变化。历史文件保留制作时的版本信息、试验数据和当时的效果。
4. **本次发布**　Windows 试玩和 UE 工程为 v0.6.0 R6.1。本次整理采用已有录像、静态检查和网站测试，未为发布另行运行游戏采集画面。

## 公开范围

项目开放浏览和下载。工程保留源码、地图、引擎内容、制作原件、制作记录与评审资料。编辑器本机编译模块可重新生成。发布副本中的服务任务号改为部件代号，移除账户余额和工作区私有路径等记录。项目二进制保留原始数据，可能含制作时的导入文件名。账号凭据、声线配置和本机缓存未作为发布资料提供。

作者未另行指定整库开源许可证或素材再授权条款。第三方组件、技术、商标与原有素材的权利归相应权利人。网页三维浏览器使用 [Three.js，MIT 许可文本](docs/THREE-LICENSE.txt)。Windows 包内附运行时组件通知。

## English credits

**huangxin-design** originated the e-waste and marine rescue concept, chose the visual direction, set combat and pacing priorities, playtested the game and supplied the capture. The two-slot inventory, enemy roles, boss phases and recovery receipt were author decisions.

Tripo H3.5 generated 25 initial assets from text prompts. AI assisted with concept illustrations, Blender scripting, reduction and baking, C++ systems, UI, offline checks, editing and this exhibit. Sound contributed synthetic port announcements and selected effects. The capture is v0.5.6. The project and playable package are v0.6.0 R6.1. Offline renders and concept illustrations are identified separately.

The public files are available for inspection and download. No project-wide open-source or asset redistribution licence has been selected by the author. Third-party components retain their respective notices.

Unreal® Engine is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.
