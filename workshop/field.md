[← 大海拒收](../README.md)　·　[English interactive map](https://huangxin-design.github.io/the-sea-says-no/en.html#map)　·　[Weapons](https://huangxin-design.github.io/the-sea-says-no/en.html#guns)

# 第一关　/　退货窗口

有两种办法走出第一座黄棚。往左跑上坡道，先处理俯冲的断翼鳐。或者把脚步放慢一点，等右边的裂线蛛越过碎屏机，再让机器反冲。决定的依据是爪声和眼前这条路。

[![R6.1 opening formation · offline Blender study](../docs/img/first-wing.jpg)](../docs/img/first-wing.jpg)

这张图按工程坐标在 Blender 中还原。**R6.1** 为 22 台主力机各配了两台侧翼机，合计 66 个警戒驻点。下表的接战上限是区域内同时参战的敌机数，同时预警是其中最多有几台可以一起准备攻击。

## 港区路线　/　Port route

[![Harbour sections](../media/coast.jpg)](https://huangxin-design.github.io/the-sea-says-no/#map)

| 区域 | 驻点 | 接战上限 | 同时预警 | 转移或反制 | 场内广播 |
| --- | ---: | ---: | ---: | --- | --- |
| [01 碎屏场](https://huangxin-design.github.io/the-sea-says-no/#port/1) | 9 | 5 | 2 | 正面旧电视把你的视线钉在路中央。听右边的爪声，往左侧坡道退。等裂线蛛冲进来，按 E 让破碎机反冲，同时补弹。 | [▶ 旧电视已停播。里面的铅，还在往海里漏。](../docs/sound/glass.wav) |
| [02 过滤潮池](https://huangxin-design.github.io/the-sea-says-no/#port/2) | 9 | 6 | 2 | 高架能绕开正面盾牌。沿着绿罐找到阀门，松开瞄准按 E，打断防护和治疗、补满护盾，还能开闸救出第一条鱼。 | [▶ 本港水质检测合格。取样地点，饮水机。](../docs/sound/sample.wav) |
| [03 吊装区](https://huangxin-design.github.io/the-sea-says-no/#port/3) | 9 | 6 | 2 | 先从门架下穿过，再往左侧控制台绕。追兵进了黄线才放抓斗。砸下去的那一刻，区域内的你也会受伤。 | [▶ 这卷废电缆，曾经缠住三只海龟。](../docs/sound/cable.wav) |
| [04 七号闸门](https://huangxin-design.github.io/the-sea-says-no/#port/4) | 9 | 6 | 2 | 打碎挡板走中线，或踏上升降板抢先换高度。板前右侧能找到引雷栓，过板后左侧有熔炉。你只能带走两把枪。 | [▶ 七号码头，只拦船。旧电视，免检通行。](../docs/sound/gate.wav) |
| [05 干船坞](https://huangxin-design.github.io/the-sea-says-no/#port/5) | 15 | 7 | 3 | 针塔打完会换射位。利用这个间隙切掉治疗支援，再从掩体侧面射击蓝盾后方的机身。 | [▶ 排污管已延长两公里。现在，岸上闻不到了。](../docs/sound/pipe.wav) |
| [06 吊车栈桥](https://huangxin-design.github.io/the-sea-says-no/#port/6) | 15 | 8 | 3 | 齿轮飞盘会飞回来，掩体后也有追上来的侧翼。换匣前先看脚下，给自己留出第二次横移的位置。 | [▶ 请勿向海里丢弃旧家电。这项业务，本市专营。](../docs/sound/city.wav) |
| [07 海堤](https://huangxin-design.github.io/the-sea-says-no/#port/7) | — | — | — | 重钳的低浪要跳，主炮的高扫要蹲。三段依次瞄准 1、3、2 号中继。留意抢修、放电和冰冻幼蟹。最后按 E 停泵，寄居蟹回到海里。 | [▶ 小螃蟹换了六次壳。每次，都是我们的旧家电。](../docs/sound/shell.wav) |

[66 个驻点](../docs/img/route.jpg)　·　[进入交战与预警](../game/Source/Dock07Run/Squad.h)　·　[编队行为](../game/Source/Dock07Run/Formation.cpp)　·　[前港交互](../game/Source/Dock07Run/Quay.cpp)　·　[齿轮与绞索](../game/Source/Dock07Run/PortAttacks.cpp)

## 开局手上的两把枪

K7 连射，P8 点放。按 **B** 查看两把武器的词条和回路。想换掉 P8，在箱前按 **2**，松开瞄准再按 **E**。原枪留在箱中，想换回来仍能取走。决定拆解时，朝地面的旧枪按住 **X** 约 0.55 秒。

[![Weapons](../media/weapons.jpg)](https://huangxin-design.github.io/the-sea-says-no/#guns)

| 武器与结构 | 弹量 / 间隔 / 弱点 | 换弹和射击 | 受击 | 在哪儿拿 | 声音 |
| --- | --- | --- | --- | --- | --- |
| [K7 断流](https://huangxin-design.github.io/the-sea-says-no/#model/arm-k7)<br>[自动卡宾步枪](https://huangxin-design.github.io/the-sea-says-no/#gun/k7) | 22 发<br>111 ms<br>×1.70 | 直匣从下方推入。六发连射先向右爬，再往左收。 | 开局闪电弹让机身轻摇，触点上跳出短弧。 | 开局 1 号位 | [▶ 开火与换弹](../docs/sound/gun0.wav)<br>[▶ 命中](../docs/sound/hit0.wav) |
| [破堤者 12](https://huangxin-design.github.io/the-sea-says-no/#model/arm-12)<br>[霰弹枪](https://huangxin-design.github.io/the-sea-says-no/#gun/12) | 6 发<br>550 ms<br>×1.35 | 掀开仓扣换弹鼓。击发后，低频重击跟着抽壳机构再响一次。 | 六米内，同一发至少三粒打进轻型机，才有机会把它击飞。 | 碎屏场 · 主力重装拆解机 | [▶ 开火与换弹](../docs/sound/gun1.wav)<br>[▶ 命中](../docs/sound/hit1.wav) |
| [远潮 M42](https://huangxin-design.github.io/the-sea-says-no/#model/arm-m42)<br>[精确步枪](https://huangxin-design.github.io/the-sea-says-no/#gun/m42) | 7 发<br>500 ms<br>×2.50 | 短匣从侧面入位。枪声锐利，随后能听见棘轮回位。 | 穿板声短而尖，机身被弹着点带向一侧。 | 过滤潮池 · 主力针塔 | [▶ 开火与换弹](../docs/sound/gun2.wav)<br>[▶ 命中](../docs/sound/hit2.wav) |
| [引雷栓 T9](https://huangxin-design.github.io/the-sea-says-no/#model/arm-t9)<br>[闪电步枪](https://huangxin-design.github.io/the-sea-says-no/#gun/t9) | 15 发<br>182 ms<br>×1.55 | 断开触点，将电芯沿斜轨推入。开火时两侧电极交替放电。 | 短时间连续三次直击，普通目标会短暂瘫痪，电弧跟随机体抽动。 | 七号闸门 · 升降板前右侧 | [▶ 开火与换弹](../docs/sound/gun3.wav)<br>[▶ 命中](../docs/sound/hit3.wav) |
| [熔炉 F6](https://huangxin-design.github.io/the-sea-says-no/#model/arm-f6)<br>[喷火器](https://huangxin-design.github.io/the-sea-says-no/#gun/f6) | 32 发<br>167 ms<br>×1.30 | 换罐先关阀。点火后保持压力，松手时最后一声是泄压。 | 漆面爆开。停火后，余烬每 0.4 秒烧一次，最多叠三层。 | 七号闸门 · 升降板后左侧 | [▶ 开火与换弹](../docs/sound/gun4.wav)<br>[▶ 命中](../docs/sound/hit4.wav) |
| [铆钉 P8](https://huangxin-design.github.io/the-sea-says-no/#model/arm-p8)<br>[半自动手枪](https://huangxin-design.github.io/the-sea-says-no/#gun/p8) | 10 发<br>245 ms<br>×2.35 | 留一发换匣只需轻压。打空后换弹，最后会多响一次滑套闭锁。 | 命中时机体单侧弹开。听铆击，再听清脆的金属回声。 | 开局 2 号位 | [▶ 开火与换弹](../docs/sound/gun5.wav)<br>[▶ 命中](../docs/sound/hit5.wav) |
| [破港 R4](https://huangxin-design.github.io/the-sea-says-no/#model/arm-r4)<br>[火箭发射器](https://huangxin-design.github.io/the-sea-says-no/#gun/r4) | 2 发<br>1100 ms<br>×1.20 | 后盖解锁，弹筒侧入。先短顶，再来一次更沉的肩部反冲。 | 爆风推开轻型机体。直击与近处的溅射分别计算。 | 吊装区 · 主力重装拆解机 | [▶ 开火与换弹](../docs/sound/gun6.wav)<br>[▶ 命中](../docs/sound/hit6.wav) |

上表展示基础值。装备词条、过载、弱点和敌人外层都会改变当前读数。开火与换弹节选自 `Review/Hammer/Seven.wav`，受击对照节选自 `Review/Contact/Impact.wav`。每段的[原文件和入点](../docs/sound/tracks.json)都可追溯。

| 供弹与瞄具 | 后坐和命中 |
| --- | --- |
| [![Feed](../docs/img/reload.jpg)](../docs/img/reload.jpg) | [![Recoil](../docs/img/handling.jpg)](../docs/img/handling.jpg) |
| [![Sights](../docs/img/sights.jpg)](../docs/img/sights.jpg) | [![Muzzle](../docs/img/muzzle.jpg)](../docs/img/muzzle.jpg) |

[枪械参数](../game/Source/Dock07Run/Arsenal.h)　·　[装配件](../game/Source/Dock07Run/Rigging.cpp)　·　[音效时点](../game/Source/Dock07Run/WeaponFX.h)　·　[受击反应](../game/Source/Dock07Run/HitResponse.cpp)

## 上了海堤，先看脚下

对寄居蟹打身体也能造成伤害。机体上的三座中继按 **1 → 3 → 2** 的顺序亮起。第一段重钳激起的低浪需要跳过，第二段可以在浮雷到达前先击破，第三段主炮高扫要按住左 Ctrl 下蹲。

绿色抢修蟹伸线拖慢你，回到首领旁还会修复防护。打掉背部电池可以反向电击中继。红蟹放电，蓝蟹冻结，点火后都会停住。看到脚底的危险区，先撤再开镜。

[寄居蟹装配研究](../docs/gallery/study-037-2.jpg)　·　[攻击状态](../game/Source/Dock07Run/Breakwater.cpp)　·　[机械幼蟹](../game/Source/Dock07Run/ShoreCrabs.cpp)

## 三扇放生闸

| 行动 | 回执变化 |
| --- | --- |
| 没有电池也能停泵 | 寄居蟹获救 |
| 拿回一到三节废电池 | 每节供电打开一扇闸，每扇闸有一条海鱼 |
| 再开过滤潮池的阀门 | 独立救出第四条鱼 |
| 回收更多电池或拆解掉落武器 | 继续累计电子垃圾，不重复计鱼，不给闸门额外供电 |

[行动完成样张](../docs/gallery/receipt.jpg)　·　[放生时序](../game/Source/Dock07Run/Shore.cpp)　·　[存档和进度](../game/Source/Dock07Run/HarborLedger.cpp)
