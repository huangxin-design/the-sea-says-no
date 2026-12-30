<p align="center"><a href="https://huangxin-design.github.io/the-sea-says-no/#watch"><img src="docs/img/title.jpg" width="100%" alt="大海拒收 · 雷潮，点开看 60 秒实机"></a></p>

<div align="center">

# 大海拒收 · 雷潮

**[▶ 60 秒实机](https://huangxin-design.github.io/the-sea-says-no/#watch)　 /　 [项目册 PDF](https://huangxin-design.github.io/the-sea-says-no/Stormbreak-Project-CN.pdf)　 /　 [Windows 试玩 ↓](https://github.com/huangxin-design/the-sea-says-no/releases/download/v0.6.0-r6.1/Dock07_Storm_v060_R6_1_Windows.zip)　 /　 [拆解 3D 模型](https://huangxin-design.github.io/the-sea-says-no/#model/carrier)　 /　 [制作档案](https://huangxin-design.github.io/the-sea-says-no/files.html)　 /　 [English](README.en.md)**

[huangxin-design](https://github.com/huangxin-design)　 ·　 Unreal Engine 5.8.4　 ·　 Tripo H3.5　 ·　 Blender　 ·　 环保主题 FPS

</div>

> “欢迎来到宝藏之城。这里的每一件垃圾，都曾是您的梦想。”

宝藏之城宣布，电子垃圾已经实现零填埋。没人提过那片海。直到一只寄居蟹，背着几代人淘汰的家电，爬回来退货。

你在海洋退运处上班。带两把枪穿过六个交战区，拆掉蟹背的三座中继，关停排污泵。最后一件工作，是让它活着回到海里。

**[打开 13 页互动项目册](https://huangxin-design.github.io/the-sea-says-no/brief.html)**　·　[手机分享图](https://huangxin-design.github.io/the-sea-says-no/Stormbreak-Card-CN.jpg)　点图拆开寄居蟹的背壳，拖动查看 07 号门的两轮材质，或对比电弧与喷火的声音。

## 01　从 07 号门打到海堤

<a href="https://huangxin-design.github.io/the-sea-says-no/#watch"><picture><source media="(prefers-reduced-motion: reduce)" srcset="docs/photos/relay.jpg"><img src="media/dock-07.webp" width="100%" alt="实机预览，点开播放带现场声音和中英字幕的完整剪辑"></picture></a>

上图是静音预览。点击播放带原声的 60 秒成片，港务局会一本正经地提醒你配合安保人员的瞄准。

| 入口的电视机 | 火焰穿过盾墙 |
| --- | --- |
| [![Gate 07](docs/photos/entrance.jpg)](https://huangxin-design.github.io/the-sea-says-no/#shot/1) | [![Flame](docs/photos/flame.jpg)](https://huangxin-design.github.io/the-sea-says-no/#shot/11) |
| **远潮瞄准镜** | **寄居蟹展开双盘** |
| [![M42](docs/photos/sniper.jpg)](https://huangxin-design.github.io/the-sea-says-no/#shot/10) | [![Seawall](docs/photos/relay.jpg)](https://huangxin-design.github.io/the-sea-says-no/#shot/15) |

[**下载 1080p60 成片 · CC**](https://github.com/huangxin-design/the-sea-says-no/releases/download/v0.6.0-r6.1/Stormbreak-Gameplay-60s-CC.mp4)　·　[22 张无损帧](https://github.com/huangxin-design/the-sea-says-no/releases/download/v0.6.0-r6.1/Stormbreak-Frames-1080p-PNG.zip)　·　[逐帧出处与剪辑表](workshop/capture.md)　·　[制作纪实 · 1440p](https://huangxin-design.github.io/the-sea-says-no/files.html#film)

**版本说明**　实机剪辑和截图取自 huangxin-design 录制的 v0.5.6。当前试玩版为 **v0.6.0 R6.1**。下方新版模型、装配图和布景图来自工程与 Blender 离线渲染。

## 02　首领的外壳，玩家的目标

[![Hermit crab · 18-node relay rig](media/relay-rig.jpg)](https://huangxin-design.github.io/the-sea-says-no/#model/carrier)

寄居蟹背着半座废港。它想回海里，背上的设备却还在开火。重钳制造贴地浪，双盘撒下浮雷，狂暴时主炮横扫。脚边还有抢修、放电和冰冻三种幼蟹。命中身体也能造成伤害。想让炮火早点停下来，就瞄准亮起的中继。

[**拖动滑杆拆开 18 个节点 ↗**](https://huangxin-design.github.io/the-sea-says-no/#model/carrier)　·　[本体](https://huangxin-design.github.io/the-sea-says-no/#model/leviathan)　·　[电子背壳](https://huangxin-design.github.io/the-sea-says-no/#model/carapace)　·　[液压钳](https://huangxin-design.github.io/the-sea-says-no/#model/crusher)　·　[机械幼蟹](https://huangxin-design.github.io/the-sea-says-no/#model/brood)

<details>
<summary><b>展开 25 件原始部件的游戏版图鉴</b></summary>

[![25 assets](media/inventory.jpg)](workshop/assets.md)

11 件生物与机体，7 件枪身与模组，7 件港机与道具。图鉴用减面后的模型渲染。每件都有原始提示词、GLB、FBX、贴图和 UE 资产路径。

</details>

## 03　先看白模，再看蓝漆

[![Shield guard · Clay, base colour, PBR and texture channels](media/guard-finish.jpg)](https://huangxin-design.github.io/the-sea-says-no/#lab/guard)

盾牌手的提示词里，特意留出两侧平整的安装位。Tripo 只生成机体。旋翼、防盾和守护行为在后续装配与逻辑中完成。对照图的三栏使用同一个减面模型和机位，便于判断蓝漆、金属反光和凹槽各自贡献了什么。

| 工序 | 制作决定 | 可核对的原件 |
| --- | --- | --- |
| Tripo H3.5 | 分件定义轮廓、结构和装配留口，保留 25 份文字输入与输出 |  [盾手制作单](https://huangxin-design.github.io/the-sea-says-no/#process/guard) |
| Blender | 按设计尺寸匹配轴向和枢轴，保护边界减面，再回查原始网格烘焙遮蔽 | [RebakeTripo.py](game/SourceArt/Workbench/RebakeTripo.py) |
| Unreal Engine | 导入 FBX 及底色、ORM 和法线，分开驱动可动部件 | [Rigging.cpp](game/Source/Dock07Run/Rigging.cpp) |

**1,638,898 → 388,482** 个三角面，减少 **76.3%**。统计范围为 25 件 Tripo 初模及对应的游戏网格。

[37 个交互模型图鉴](workshop/assets.md)　·　[减面与烘焙记录](workshop/surface.md)　·　[111 张透明 PNG](https://huangxin-design.github.io/the-sea-says-no/files.html#studio)　·　[原始模型和贴图](https://huangxin-design.github.io/the-sea-says-no/files.html#assets)

## 04　码头本身就是一件武器

[![Four port cutaway models](media/coast.jpg)](https://huangxin-design.github.io/the-sea-says-no/#map)

碎屏场里，正前方的电视机先吸引你的视线。右边传来金属爪声，左上方的断翼鳐开始俯冲。你可以往高处退，也可以等它们钻进黄棚，松开瞄准，按 **E** 让破碎机反冲。

R6.1 把 **22 台主力和 44 台侧翼** 放进六段相连的场地。每个区域都限制参战的敌人数量，也限制同时准备攻击的敌人数。海堤上的寄居蟹和它放出的幼蟹另计。

[![Gate 07 · Prototype and baked paint](docs/gallery/gate-study.jpg)](docs/gallery/gate-study.jpg)

同一处 07 号入口的两轮布景。门牌上的白字在钢板接缝处断开，地面箭头也会随水泥板磨损。

[对照最初的美术参考](docs/gallery/reference.jpg)　·　[07 号门剖面](https://huangxin-design.github.io/the-sea-says-no/#model/port-4)　·　[66 个驻点](docs/img/route.jpg)　·　[逐区地图与广播](https://huangxin-design.github.io/the-sea-says-no/#map)

## 05　七把枪，你带哪两把？

[![Seven weapons, feed systems and P8 slide assembly](media/weapons.jpg)](https://huangxin-design.github.io/the-sea-says-no/#guns)

给铆钉 P8 留最后一发，按 **R** 换匣。下一轮打空再换，滑套会停在后方。新弹匣到位时，多了一声清脆的闭锁声。换成 T9，得沿斜轨推入电芯。拿起 F6，又得先关阀，再换罐。

[拆开 P8](https://huangxin-design.github.io/the-sea-says-no/#model/arm-p8)　·　[试听开火、换弹与命中](https://huangxin-design.github.io/the-sea-says-no/#gun/p8)　·　[各型号和路线](workshop/field.md)　·　[换弹动作](docs/img/reload.jpg)　·　[后坐轨迹](docs/img/handling.jpg)　·　[弹着效果](docs/img/muzzle.jpg)

## 06　行动结束，海洋退运处开出回执

[![Example of the recovery and animal rescue receipt](docs/gallery/receipt.jpg)](game/Source/Dock07Run/Shore.cpp)

回收电池和拆解武器按件记账。前三节废电池给三扇放生闸供电，过滤潮池还有一条鱼。换枪不会重复计数。上图为结算界面样张，数字随本次行动改变。

| 署名与分工 | 实际负责的工作 |
| --- | --- |
| [**huangxin-design**](https://github.com/huangxin-design) | 提出电子垃圾与海洋救援主题，确定视觉方向、战斗取舍、武器手感和敌人分工。亲自试玩、反馈并录制画面。 |
| **Tripo H3.5** | 依据原创文字生成 25 件带材质的三维初模。 |
| **AI 辅助制作** | 方案推敲、插画、Blender 加工脚本、材质烘焙、UE C++、离线校验、剪辑与展台。Sound 辅助制作广播和部分音效。 |

[完整分工及权利说明](CREDITS.md)　·　[工程代码](game/Source/Dock07Run)　·　[制作脚本](game/SourceArt/Workbench)　·　[测试文件](game/Tests)

---

### 到你接班了

**[下载 Windows x64 试玩包 · 1.11 GB](https://github.com/huangxin-design/the-sea-says-no/releases/download/v0.6.0-r6.1/Dock07_Storm_v060_R6_1_Windows.zip)**　　[下载 UE 工程与原件](https://huangxin-design.github.io/the-sea-says-no/files.html)　　[还原步骤](workshop/restore.md)　　[Release ↗](https://github.com/huangxin-design/the-sea-says-no/releases/tag/v0.6.0-r6.1)

试玩只需 Windows ZIP。完整解压后手动打开 `Dock07_Windows/Dock07Run.exe`。仓库中可直接浏览源码和展示模型。UE 地图和大型资产在 Releases 分包下载。

完整发布含 55 个文件，合计 19.30 GB。每个发布包都已与 GitHub 返回的大小和 SHA-256 核对。
