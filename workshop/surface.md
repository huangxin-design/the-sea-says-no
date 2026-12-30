[← 大海拒收](../README.md)　·　[English material viewer](https://huangxin-design.github.io/the-sea-says-no/en.html#making)　·　[资产表](assets.md)

# 从 Tripo 到 UE　/　盾牌手、手枪和七号闸门

[![盾牌手的三个通道与贴图](../media/guard-finish.jpg)](https://huangxin-design.github.io/the-sea-says-no/#process/guard)

## 01　把接口留给装配

盾牌手要替同伴挡枪。第一步是让玩家隔着一排敌人，仍能读出它朝哪边看。机体正前方只有一颗圆形信号灯，蓝色块面集中在两侧，背面露出散热片。给 Tripo 的文字把两侧接头留平，旋翼和防盾另做。这样换守护目标时，机体、旋翼和防御面可以分别调整。

[盾牌手原始提示词与四张过程图](https://huangxin-design.github.io/the-sea-says-no/#process/guard)　·　[19 件机体、武器与部件](../game/SourceArt/Tripo/Jobs.json)　·　[6 件前港道具](../game/SourceArt/Quay/Jobs.json)

| Tripo 预览 | 减面白模 | 基础色 | Blender 材质 |
| --- | --- | --- | --- |
| ![Tripo](../docs/thumbs/guard.webp) | ![Clay](../docs/plates/guard-clay.webp) | ![Base](../docs/plates/guard-color.webp) | ![PBR](../docs/plates/guard.webp) |
| ![Tripo](../docs/thumbs/spider.webp) | ![Clay](../docs/plates/spider-clay.webp) | ![Base](../docs/plates/spider-color.webp) | ![PBR](../docs/plates/spider.webp) |
| ![Tripo](../docs/thumbs/pistol.webp) | ![Clay](../docs/plates/pistol-clay.webp) | ![Base](../docs/plates/pistol-color.webp) | ![PBR](../docs/plates/pistol.webp) |

最左列沿用平台预览的视角。其余三栏在同一游戏网格上固定相机。白模用来检查轮廓，底色关掉明暗干扰，最后一栏加回材质和灯光。实机对照另见[作者录制的镜头](capture.md)。

## 02　保护轮廓，把凹槽交给贴图

先将完整几何按工程轴向、包围尺寸和装配中心配准，用它建立空间索引。为边界顶点加权，再让 Blender 的 Decimate 修改器收减内部三角面。低模上的每个取样点沿半球方向朝原始几何投射短线，记录插槽、面板之间和遮挡处的局部明暗。**这里的取样数是几何遮蔽查询次数**，画面渲染的采样另计。

| 单件 | 原始三角面 | 减面后 | 几何遮蔽查询 | 原图尺寸 |
| --- | ---: | ---: | ---: | ---: |
| [盾牌手](https://huangxin-design.github.io/the-sea-says-no/#lab/guard) | 61,464 | 14,948 | 146,840 | 4096 × 4096 共用 |
| [电缆叉车](https://huangxin-design.github.io/the-sea-says-no/#lab/fork) | 59,658 | 19,288 | 303,424 | 4096 × 4096 共用 |
| [铆钉 P8 枪身](https://huangxin-design.github.io/the-sea-says-no/#lab/pistol) | 50,634 | 13,198 | 315,216 | 2048 × 2048 |
| [寄居蟹本体](https://huangxin-design.github.io/the-sea-says-no/#model/leviathan) | 143,798 | 35,700 | 355,120 | 4096 × 4096 共用 |
| **全部 25 件** | **1,638,898** | **388,482** | **5,045,720** | **9 组贴图** |

前 16 件部件每顶点 20 次取样，6 件前港资产用 32 次。独立贴图的治疗机和两件枪身用 48 次。共用 `T_S_Crew` 的四件机体分占四格，每格在 2048 像素的范围内向内留 8 像素，内容宽度为 2032。网页预览图另行缩小。

[机身尺寸与适配](../game/SourceArt/Workbench/Fit.json) · [减面与遮蔽](../game/SourceArt/Workbench/RebakeTripo.py) · [前港资产](../game/SourceArt/Workbench/BakeHarborProps.py) · [机体报告](../game/SourceArt/Surge/TripoBake.json) · [前港报告](../game/SourceArt/Quay/Baked.json) · [治疗机](../game/SourceArt/Rescue/MedicBake.json) · [P8](../game/SourceArt/Breakers/PistolBake.json) · [R4](../game/SourceArt/Breakers/RocketBake.json)

## 03　枪身要能运动

[![P8 金属表面](../docs/gallery/metal.jpg)](../docs/gallery/metal.jpg)

P8 是一件适合近看的例子。初模提供枪身，前景展示把滑套、供弹和瞄具分开。先在[拆解视图](https://huangxin-design.github.io/the-sea-says-no/#model/arm-p8)拉开间隙，再看[换弹过程](../docs/img/reload.jpg)。留弹和空仓两种情况下，滑套最后的停位不同。

- **BC** 保存字样、漆色和掉漆边界。
- **ORM** 的红、绿、蓝通道分别控制遮蔽、粗糙度和金属度。枪械脚本还在部分图集的透明通道存发光遮罩。
- **NRM** 记录切线空间的表面方向。网页 glTF 使用 OpenGL 的法线方向，转换副本时反转绿色通道，UE 原件保留原来的方向。

[枪械贴图处理](../game/SourceArt/Workbench/BakeGunMaps.py)　·　[装配定位](../game/SourceArt/Rigging/Placement.json)　·　[运动逻辑](../game/Source/Dock07Run/Rigging.cpp)

## 04　码头上的锈怎么长

| 视觉目标 | 码头局部 |
| --- | --- |
| [![Drydock B](../docs/gallery/reference.jpg)](../docs/gallery/reference.jpg) | [![Gate 07](../docs/plates/port-4.webp)](https://huangxin-design.github.io/the-sea-says-no/#model/port-4) |
| 概念参考，确定橙色铁牌、黄布与剪影层次 | 从项目抽出的 07 门架局部，便于核对坡道、招牌与堆叠物 |

[![门牌分区与贴图读数](../docs/gallery/gate-study.jpg)](../docs/gallery/gate-study.jpg)

第一轮里钢板共用一处颜色，划痕很容易在下一块板上重现。分区以后，同一枚 07 字样跨过几块铁皮，在接口处断开。螺栓底下的遮蔽、脱漆处的反光变化和细划痕分别落在不同通道。地面的箭头同样要跨过真实板缝。这里是开发阶段的离线布景对比。

[闸门前后对照](../docs/img/diff.jpg)　·　[前港烘焙脚本](../game/SourceArt/Workbench/BakeQuay.py)　·　[网格与贴图原件](https://huangxin-design.github.io/the-sea-says-no/files.html#assets)

---

### How to read the plates

Start with the [guard’s original English prompt](https://huangxin-design.github.io/the-sea-says-no/en.html#process/guard). Its mounting sockets were left clear so the rotors and shield could be fitted later. The source preview has its own camera. Clay, base colour and PBR passes use one reduced mesh and the same camera in Blender. The web viewer uses lighter texture copies, with the normal map’s green channel converted for glTF.

Across the 25 Tripo parts, boundary-aware reduction took 1,638,898 triangles down to 388,482. There were 5,045,720 geometry occlusion samples. The 12 assembled studies reuse parts and are excluded from that total. Individual inputs, paths, sizes and hashes are in [provenance.json](../docs/provenance.json).
