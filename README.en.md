<p align="center"><a href="https://huangxin-design.github.io/the-sea-says-no/en.html#watch"><img src="docs/img/title.jpg" width="100%" alt="The Sea Says No · Stormbreak — watch the gameplay reel"></a></p>

<div align="center">

# The Sea Says No · Stormbreak

**[▶ Watch gameplay](https://huangxin-design.github.io/the-sea-says-no/en.html#watch)　 /　 [Project book (中文)](https://huangxin-design.github.io/the-sea-says-no/Stormbreak-Project-CN.pdf)　 /　 [Windows build ↓](https://github.com/huangxin-design/the-sea-says-no/releases/download/v0.6.0-r6.1/Dock07_Storm_v060_R6_1_Windows.zip)　 /　 [Explore in 3D](https://huangxin-design.github.io/the-sea-says-no/en.html#model/carrier)　 /　 [Archive](https://huangxin-design.github.io/the-sea-says-no/files-en.html)　 /　 [中文](README.md)**

[huangxin-design](https://github.com/huangxin-design)　 ·　 Unreal Engine 5.8.4　 ·　 Tripo H3.5　 ·　 Blender　 ·　 An FPS about e-waste

</div>

> “Welcome to Treasure City. Every piece of rubbish here was once your dream.”

Treasure City proudly sends zero electronics to landfill. Nobody mentions the sea. Then a hermit crab crawls onto the pier to return several generations of discarded appliances.

You work the returns desk. Carry two guns through six combat zones, disable the three relays on the crab’s back and shut down the outfall pump. Your last job is to get it back to sea alive.

**[Open the interactive case study (13 pages, Chinese)](https://huangxin-design.github.io/the-sea-says-no/brief.html)**　·　[Mobile poster](https://huangxin-design.github.io/the-sea-says-no/Stormbreak-Card-CN.jpg)　Select the crab to take it apart, compare two passes on Gate 07, or listen to the arc and flame weapons.

## 01　From Gate 07 to the seawall

<a href="https://huangxin-design.github.io/the-sea-says-no/en.html#watch"><picture><source media="(prefers-reduced-motion: reduce)" srcset="docs/photos/relay.jpg"><img src="media/dock-07.webp" width="100%" alt="Gameplay preview. Open the reel with in-game audio and Mandarin or English captions."></picture></a>

The preview above is silent. Play the 60-second cut with the sound on to hear the port authority politely request your cooperation with the marksmen.

| A TV at the gate | Fire at the shield wall |
| --- | --- |
| [![Gate 07](docs/photos/entrance.jpg)](https://huangxin-design.github.io/the-sea-says-no/en.html#shot/1) | [![Flame](docs/photos/flame.jpg)](https://huangxin-design.github.io/the-sea-says-no/en.html#shot/11) |
| **Through the M42 scope** | **The twin dishes deploy** |
| [![M42](docs/photos/sniper.jpg)](https://huangxin-design.github.io/the-sea-says-no/en.html#shot/10) | [![Seawall](docs/photos/relay.jpg)](https://huangxin-design.github.io/the-sea-says-no/en.html#shot/15) |

[**1080p60 master · CC**](https://github.com/huangxin-design/the-sea-says-no/releases/download/v0.6.0-r6.1/Stormbreak-Gameplay-60s-CC.mp4)　·　[22 PNG frames](https://github.com/huangxin-design/the-sea-says-no/releases/download/v0.6.0-r6.1/Stormbreak-Frames-1080p-PNG.zip)　·　[Capture log and cut list](workshop/capture.md)　·　[Making of · 1440p](https://huangxin-design.github.io/the-sea-says-no/files-en.html#film)

**Versions**　The footage and screenshots come from huangxin-design’s **v0.5.6** recording. The playable build is **v0.6.0 R6.1**. The new models, assembly studies and staged views below come from the project and offline Blender renders.

## 02　Take the shell apart

[![Hermit crab · 18-node relay rig](media/relay-rig.jpg)](https://huangxin-design.github.io/the-sea-says-no/en.html#model/carrier)

The crab wants to get back to sea. The scrapyard on its back is still shooting. A heavy pincer sends low waves across the deck, twin dishes scatter mines and an enraged cannon sweeps high. Repair, shock and freeze drones nip at your heels. Body hits count. The lit relay is the fastest way to silence the rig.

[**Pull apart all 18 nodes ↗**](https://huangxin-design.github.io/the-sea-says-no/en.html#model/carrier)　·　[Body](https://huangxin-design.github.io/the-sea-says-no/en.html#model/leviathan)　·　[Shell](https://huangxin-design.github.io/the-sea-says-no/en.html#model/carapace)　·　[Pincer](https://huangxin-design.github.io/the-sea-says-no/en.html#model/crusher)　·　[Drone](https://huangxin-design.github.io/the-sea-says-no/en.html#model/brood)

<details>
<summary><b>Open the catalogue of all 25 game-ready parts</b></summary>

[![25 assets](media/inventory.jpg)](workshop/assets.md)

11 creatures and machine housings, 7 receivers and modules, and 7 dock props. This sheet uses the reduced meshes. Each entry links the original prompt to the GLB, FBX, texture set and UE asset.

</details>

## 03　From clay to chipped cobalt

[![Shield guard · Clay, base colour, PBR and texture channels](media/guard-finish.jpg)](https://huangxin-design.github.io/the-sea-says-no/en.html#lab/guard)

The brief for the shield guard asks for flat mounting sockets on both sides. Tripo supplies the housing. Rotors, shielding and protective behaviour come later. The three passes share one reduced mesh and camera, so you can isolate the paint, metal response and recesses.

| Stage | Decision | Evidence |
| --- | --- | --- |
| Tripo H3.5 | Specify each silhouette and attachment point. Keep 25 inputs and outputs. |  [Guard brief](https://huangxin-design.github.io/the-sea-says-no/en.html#process/guard) |
| Blender | Fit scale, axes and pivots, protect boundaries during reduction, then sample occlusion against the original. | [RebakeTripo.py](game/SourceArt/Workbench/RebakeTripo.py) |
| Unreal Engine | Import FBXs and material maps. Animate moving parts independently. | [Rigging.cpp](game/Source/Dock07Run/Rigging.cpp) |

**1,638,898 → 388,482** triangles, a **76.3%** reduction across these 25 parts.

[All 37 models](workshop/assets.md)　·　[Bake log](workshop/surface.md)　·　[111 transparent PNGs](https://huangxin-design.github.io/the-sea-says-no/files-en.html#studio)　·　[Source meshes and textures](https://huangxin-design.github.io/the-sea-says-no/files-en.html#assets)

## 04　Turn the dock into a weapon

[![Four port cutaway models](media/coast.jpg)](https://huangxin-design.github.io/the-sea-says-no/en.html#map)

A CRT holds your gaze straight ahead. Metal claws click to your right. A ray dives from the left. Take the high route, or wait for both to reach the yellow canopy, drop your sights and press **E** to kick the shredder into reverse.

R6.1 spreads **22 leads and 44 flankers** across six consecutive spaces. Each area limits active enemies and simultaneous attack wind-ups. The crab and its drones are counted separately.

[![Gate 07 · Prototype and baked paint](docs/gallery/gate-study.jpg)](docs/gallery/gate-study.jpg)

Two passes on Gate 07. The painted numerals break at the steel seams. The direction arrow wears away where the concrete slabs meet.

[Concept reference](docs/gallery/reference.jpg)　·　[Gate cutaway](https://huangxin-design.github.io/the-sea-says-no/en.html#model/port-4)　·　[66 sentries](docs/img/route.jpg)　·　[Map and radio](https://huangxin-design.github.io/the-sea-says-no/en.html#map)

## 05　Which two guns will you carry?

[![Seven weapons, feed systems and P8 slide assembly](media/weapons.jpg)](https://huangxin-design.github.io/the-sea-says-no/en.html#guns)

Reload the P8 with one round left. Now empty it. This time the slide locks back and snaps home with an extra click when the magazine seats. The T9 accepts a cell at an angle. The F6 makes you close the tank valve first.

[Explode the P8](https://huangxin-design.github.io/the-sea-says-no/en.html#model/arm-p8)　·　[Hear fire, reload and impact](https://huangxin-design.github.io/the-sea-says-no/en.html#gun/p8)　·　[Weapon and route book](workshop/field.md)　·　[Reload poses](docs/img/reload.jpg)　·　[Recoil](docs/img/handling.jpg)　·　[Impact studies](docs/img/muzzle.jpg)

## 06　A receipt for the sea

[![Example of the recovery and animal rescue receipt](docs/gallery/receipt.jpg)](game/Source/Dock07Run/Shore.cpp)

Recovered batteries and dismantled guns count individually. The first three batteries power three release gates. The filter pools hide one more fish. Swapping weapons never inflates the total. The example receipt above changes with each run.

| Credits | Responsibility |
| --- | --- |
| [**huangxin-design**](https://github.com/huangxin-design) | Conceived the e-waste and rescue premise. Directed the visuals, combat choices, weapon feel and enemy roles. Playtested, gave feedback and recorded gameplay. |
| **Tripo H3.5** | Generated 25 textured base meshes from original text briefs. |
| **AI assistance** | Design iteration, illustration, Blender scripts, material baking, UE C++, offline checks, editing and the web gallery. Sound assisted with announcements and selected effects. |

[Detailed credits and rights](CREDITS.md)　·　[Source code](game/Source/Dock07Run)　·　[Workshop scripts](game/SourceArt/Workbench)　·　[Tests](game/Tests)

---

### Your shift starts here

**[Windows x64 game · 1.11 GB](https://github.com/huangxin-design/the-sea-says-no/releases/download/v0.6.0-r6.1/Dock07_Storm_v060_R6_1_Windows.zip)**　　[Get UE project and source assets](https://huangxin-design.github.io/the-sea-says-no/files-en.html)　　[Restoration guide](workshop/restore.md)　　[Release ↗](https://github.com/huangxin-design/the-sea-says-no/releases/tag/v0.6.0-r6.1)

For play, extract the entire Windows ZIP and start `Dock07_Windows/Dock07Run.exe` manually. Browse code and the exhibit here. The UE map and large assets are distributed in Releases.

The game, reel, core Unreal project and source models are available. Historical material is uploading in batches. The catalogue marks pending items.
