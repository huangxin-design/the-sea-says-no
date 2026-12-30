[← 大海拒收](../README.md)　·　[English catalogue](https://huangxin-design.github.io/the-sea-says-no/files-en.html)　·　[GitHub Release](https://github.com/huangxin-design/the-sea-says-no/releases/tag/v0.6.0-r6.1)

# 下载与还原　/　Release guide

## 只想玩第一关

[Windows x64 / R6.1 · 1.11 GB](https://github.com/huangxin-design/the-sea-says-no/releases/download/v0.6.0-r6.1/Dock07_Storm_v060_R6_1_Windows.zip)

完整解压到独立文件夹，保留内部目录结构，手动打开 `Dock07_Windows/Dock07Run.exe`。试玩包不需要安装 UE 编辑器。游戏源码、网页版模型和档案可以单独取用。

## 想查看制作工程

[按文件名搜索压缩包](https://huangxin-design.github.io/the-sea-says-no/files.html)。例如，搜 [SM_T_Spider](https://huangxin-design.github.io/the-sea-says-no/files.html?q=SM_T_Spider) 可以同时定位导入的 FBX 和 UE 资产。搜 [工程的 .blend](https://huangxin-design.github.io/the-sea-says-no/files.html?q=.blend#assets) 只看当前 38 份，切换到 [历史资料](https://huangxin-design.github.io/the-sea-says-no/files.html?q=.blend#archive) 另有 3 份。

| 范围 | 下载目录 | 内容 | 解压后文件 |
| --- | --- | --- | ---: |
| UE-01 到 UE-05 | [核心工程](https://huangxin-design.github.io/the-sea-says-no/files.html#build) | .uproject、C++、配置、地图、导入资源、检查脚本与制作记录 | 1,126 |
| UE-06 到 UE-13 | [制作原件](https://huangxin-design.github.io/the-sea-says-no/files.html#assets) | 25 件 Tripo 初模及预览、38 个 Blender 文件、257 个 FBX、贴图和音频 | 810 |
| UE-14 的 01 到 05 | [评审记录](https://huangxin-design.github.io/the-sea-says-no/files.html#review) | 布景、武器、受击与声音对比 | 220 |
| **完整项目** | **18 个 ZIP** | **还原后约 6.43 GB** | **2,156** |
| 其他资料 | [Archive](https://huangxin-design.github.io/the-sea-says-no/files.html#archive) | 早期设计、制作日志、演示、专题图和视频素材 | 1,369 |
| 展示静帧 | [Studio](https://huangxin-design.github.io/the-sea-says-no/files.html#studio) | 25 × 3 张部件渲染，12 × 3 张装配渲染，透明背景 | 111 |

各个 ZIP 都可独立解压。把 UE 包解压到同一空目录，保留顶层 `Dock07Run`。入口是 `Dock07Run/Dock07Run.uproject`。需要 Unreal Engine 5.8.4 与匹配的 C++ 工具链，按本地环境重新编译项目模块。默认地图位于 `Content/Dock07/Maps/L_Dock07.umap`，对应游戏路径 `/Game/Dock07/Maps/L_Dock07`。工程包含 716 个 `.uasset` 和一张地图。

Git 中的 [game](../game) 是便于浏览的源码、脚本与精选制作记录。GitHub 自动产生的 `Source code.zip` 只含仓库快照。引擎内容与制作大文件请用上面的 UE 包。建议在独立目录还原，保留原有存档与开发文件。

## 用脚本批量取回

已克隆仓库时，在其根目录使用 Python 3.11 或更新版本。只用标准库。第一条命令只列出分组和大小。其余命令按需要选择，重复运行会核验本地文件并跳过内容一致的文件，下载中断可以续传。遇到同名但内容不同的文件，脚本停止并保留原件。

```console
python tools/fetch.py
python tools/fetch.py --set core --extract
python tools/fetch.py --set project --extract
python tools/fetch.py --pack UE-06-Tripo.zip --extract
python tools/fetch.py --set windows
```

默认输出到 `retrieved`。自选输出位置可加 `--dest`。`--set project` 包含 18 个 UE 压缩包和工程校验表。下载与还原两份都保留时，建议预留约 14 GB 空闲空间。`--set all` 会再加入影片、历史档案、试玩 ZIP 和展示渲染。`--extract` 只还原有成员索引的制作文件，试玩包保留 ZIP。下载脚本不会启动游戏、运行解压出的程序或启动编辑器。

## 校验

```console
python tools/fetch.py --set project --check
```

上面的命令离线复核已下载的工程包。添加 `--extract` 会检查已还原的文件并从压缩包补全缺失的成员。也可以手工核对 [发布包 SHA-256](../docs/catalog/SHA256SUMS.txt) 和 [工程文件 SHA-256](../docs/catalog/UE-Source-SHA256.txt)。发布包校验表不对自己求哈希。结构化的[下载索引](../docs/catalog/downloads.json)含 53 个主体条目。Release 里另有文件索引和总校验表两项。

**发布前离线还原**　用独立空目录还原全部 18 包，逐文件核对 2,156 个 SHA-256。另测了重复还原与同名冲突。此步骤只验证文件完整性，未启动游戏或编辑器。

---

## English

For play, extract the entire Windows ZIP into an empty folder. Start `Dock07_Windows/Dock07Run.exe` manually. The game is v0.6.0 R6.1. The author’s reel documents v0.5.6.

For development, extract UE-01 through UE-05 into the same empty directory. Add UE-06 through UE-13 for art and sound sources, then all five UE-14 packs for offline production reviews. Use Unreal Engine 5.8.4 with the appropriate C++ toolchain and rebuild project modules locally. The project file is `Dock07Run/Dock07Run.uproject`.

After cloning, run `python tools/fetch.py --set project --extract` from the repository root with Python 3.11 or later. It verifies each archive and its indexed members, supports resuming and stops on conflicting files. The default destination is `retrieved`. Budget about 14 GB for both archives and extracted files. The Windows package stays zipped. The tool starts neither the engine nor the game.

The full project was restored from 18 ZIP files and all 2,156 file digests matched. This is an offline integrity check. For earlier designs and video work, see the [production archive](https://huangxin-design.github.io/the-sea-says-no/files-en.html#archive).
