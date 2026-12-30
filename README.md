# 大海拒收 · 雷潮  /  The Sea Says No — Stormbreak

[![大海拒收 · 雷潮｜观看 60 秒实机剪辑](docs/img/title.jpg)](docs/film/stormbreak.mp4)

**[▶ 60 秒实机成片](docs/film/stormbreak.mp4)　｜　[实机截图](docs/photos)　｜　[关卡布置](docs/img/route.jpg)　｜　[武器拆解](docs/img/arsenal.jpg)　｜　[UE5 源码](game/Source/Dock07Run)**

> “欢迎来到宝藏之城。这里的每一件垃圾，都曾是您的梦想。”

一只寄居蟹背着废电视和港机爬回了码头。你是海洋退运处派出的回收员。打穿六个作业区，拆掉蟹背的三座中继，关停排污泵。最后，**把活着的寄居蟹送回海里**。

**huangxin-design**　·　Unreal Engine 5.8.4　·　Tripo H3.5　·　Blender　·　Windows x64

## 穿过 07 号门

![作者录制的实机画面，07 号入口](docs/photos/entrance.jpg)

![作者录制的横向火力和盾墙](docs/photos/flame.jpg)

![作者录制的海堤首领战](docs/photos/relay.jpg)

实机帧来自作者录制的 v0.5.6。当前关卡的代码版本为 v0.6.0 R6.1。六个区域共 66 台警戒机，持枪上限两把，首领与幼蟹另计。

[编队规则](game/Source/Dock07Run/Squad.h) · [枪械构成](game/Source/Dock07Run/Arsenal.h) · [动作与受击](game/Source/Dock07Run/HitResponse.cpp) · [烘焙脚本](game/SourceArt/Workbench) · [独立检查](game/Tests)

## 六个作业区，三座中继

![关卡开场与三机编队，离线场景摆放](docs/img/first-wing.jpg)

当前版本的碎屏场。右方的裂线蛛逼你离开掩体，左上方的断翼鳐把酸液投向落点。上图采用关卡坐标和 Blender 离线布置。

![从单机到侧翼，点击查看 66 个驻点](docs/img/route.jpg)

## 七种武器只能带走两把

![武器近景与换弹机构](docs/img/reload.jpg)

[拆看机匣](docs/img/arsenal.jpg)　·　[后坐轨迹](docs/img/handling.jpg)　·　[开镜视野](docs/img/sights.jpg)　·　[不同元素的命中](docs/img/muzzle.jpg)　·　[受击反馈](docs/img/damage.jpg)

## 创作分工

**huangxin-design** 决定环保主题、第一人称玩法、怪物分工、枪械手感和关卡节奏，提供视觉参考与试玩反馈，录制实机素材。Tripo 生成三维初模。AI 辅助完成脚本建模、材质加工、C++ 逻辑、离线测试、插画、音效与资料整理。Git 中的 game 目录用于浏览程序与工具源码，构建还需要工程内容资源。
