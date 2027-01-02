# 东校园生活区 · 四园建模与交互漫游

中山大学计算机图形学期末项目，2026 年 12 月 30 日。使用 C++17、OpenGL 3.3 Core 和 Blender。场景覆盖明德园、格致园、慎思园、至善园的 32 个楼号及 18 条道路与通道。两栋重点食堂通过 **Blender → OBJ / MTL → Assimp → OpenGL** 进入同一个可交互场景。

![三饭西门](docs/fieldwork3/west3.jpg)

[回收区与出口](docs/fieldwork3/return3.jpg) · [西门门廊](docs/fieldwork3/portico3.jpg) · [西外梯](docs/fieldwork3/weststep3.jpg) · [西门夜景](docs/fieldwork3/westnight.jpg) · [西墙几何检查](docs/fieldwork3/west-check.json)

[两座饭堂通行图](docs/fieldwork3/aisles.png) · [路线实测](docs/fieldwork3/clearance.json)

[原第四食堂](docs/fieldwork3/oldfour.jpg) · [至善学生活动中心](docs/fieldwork3/club.jpg) · [多功能厅](docs/fieldwork3/forum.jpg)

楼层用途依据三饭门牌及拍摄说明。二楼原第四食堂已停用。楼梯尺寸、上层室内隔断、家具和活动中心功能分区均为推定。

[实拍与语音讲解的 20 处对照](docs/fieldwork3/README.md) · [三饭长桌](docs/fieldwork3/third.jpg) · [二饭自选区](docs/fieldwork3/buffet.jpg) · [上层吊灯](docs/fieldwork3/upper.jpg) · [东门 · 门区正面](docs/atelier/eastgate-threshold.jpg)

[四园边界图](docs/atelier/Campus-Atlas.png) · [楼栋清单](docs/atelier/Campus-Buildings.csv) · [白模](docs/atelier/white.jpg) · [实机界面](docs/atelier/controls.jpg) · [验收记录](docs/fieldwork3/check.txt) · [原始方案](docs/proposal.md) · [素材与许可](THIRD_PARTY.md)

## 快速演示

Windows x64 版完整解压，保持 `Campus.exe` 和 `assets/` 同级。需要支持 OpenGL 3.3 Core 的显卡驱动及系统中文字体（Windows 微软雅黑）。启动后面对三饭西门。按 J 看回收区，再按 J 依次看门廊、外梯和夜景。按 Enter 自动穿行，再按一次切换路线。用方向键或 WASD 接管步行。按 **Z** 循环看三饭的 11 个机位，按 **M** 依次查看天井、四楼、车棚、三饭、二饭、上层餐厅及东门周边，Shift + M 反向切换，按 **H** 可隐藏面板。程序运行和离线源码编译都不需要安装 Blender。若没有出现窗口，先看启动目录下的 `campus-error.log` 并核对资源目录、字体和图形驱动。

1. 按 **5** 俯视生活区，左键单击 M11、G1、S5 或 Z11 看楼栋信息。切换面板上的白模，核对轮廓与道路。
2. 按 **J** 在 64 个建筑视角间前进，按 **Shift + J** 后退。各机位有独立光照时间和云量，切换后暂停时钟。五饭看西南门、东北阶梯和幕墙，三饭看南塔、东门、北廊和雨棚。东门片区有进校坡道、门区正面、朝东门楼正面、北面商圈、东边马路断面和明德东侧围栏 6 个机位，GOGO 另有南侧停车场与完整体量鸟瞰 2 个机位。
3. 在三饭东门按 **B** 对比柱廊阴影，再按 **0** 拉到全景，按 **L** 查看主画面三角形数改变。**T** 可以恢复日照变化。
4. **空格** 开始或停止 39 秒循环航拍。按方向键或拖动鼠标接管。按 **X** 到下穿道，按 **G** 切换步行，沿上坡通往生活区。

| 操作                        | 功能                                                                               |
| --------------------------- | ---------------------------------------------------------------------------------- |
| 0，1 / 2 / 3 / 4，5，6      | 全景，明德园 / 格致园 / 慎思园 / 至善园，平面图，拍摄点导览                        |
| 7 / 8 / 9，P，R             | 至善园 1 号、三饭南塔、五饭正门。P 轮换 10 处，R 在支持反向观察的拍摄点掉头        |
| Enter                       | 依次从三饭西门进楼、走西外梯、从东门穿至北门、穿行二饭二楼和跨楼层通道             |
| Z，Shift + Z                | 三饭楼梯、原第四食堂与活动中心的 11 个机位                                         |
| M，Shift + M                | 第三批补拍对应的 13 个室内与周边机位，正向或反向                                   |
| J，N，V，X，C，Y            | 建筑机位、补拍对照、原视频路线、周边、局部细节、林荫道上空。J 和 N 可加 Shift 反向 |
| WASD 或方向键，Q / E        | 移动，下降 / 上升。Shift 加速，Ctrl 慢速。步行时 Q / E 返回飞行                    |
| 左键单击，左键或右键拖动，F | 拾取楼号，转向，锁定鼠标持续转向。U / O 与 I / K 也能转向                          |
| G，Esc，H                   | 步行或飞行，逐级解除锁定、取消选择或退出，显隐面板                                 |
| B，L，T，方括号             | 阴影，距离分级，暂停 / 继续，前后调整 30 分钟。面板可调时间、云量、白模与标注      |

步行保持约 1.70 米视点。下穿道、宿舍内廊、至善园 1、2 号楼梯、三饭东侧长梯和北门折返梯、二饭西南外梯与室内折返梯、东门 0.8 米台地和内外坡道按近似高度跟随。允许穿墙穿过家具。没有补建寝室内部和后厨。

## 从实拍到几何

![第三食堂南端圆塔](docs/atelier/drum.jpg)

| 范围                                                      | 表现与依据                                                                                                                                                                                                                 |
| --------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [M11 第五食堂](tools/atelier/mingde.py)                    | 7 张照片定位西南双跑梯、南露台、转角幕墙及东北阶梯。屋顶加机房、风管、天窗和风机。近景 410,961 面，远景 10,214 面                                                                                                          |
| [Z11 第三食堂](tools/atelier/zhishan.py)                   | 6 张照片结合视频核对绿窗南塔、白砖柱、竖格栅和外廊。[东梯、北梯和活动中心](tools/atelier/zhishan_public.py)按楼层接通。[西门及回收区](tools/atelier/west_join.py)与外梯的连接角度为估计。近景 210,772 面，远景 11,920 面     |
| [至善园](src/courts.inl)与[沿街底商](src/zhishan_shops.inl) | 实体梯段、半圆平台、天井桥廊、空调、护栏、外廊及商铺。新增视频确认为 1 号，按实拍调整双棕榈树池、红砖地、架空停车及门窗，其他楼栋保留自身轮廓并复用内院构件                                                                |
| 明德园与慎思园                                            | [6 号楼](src/mingde6.inl)、[校医院](src/clinic.inl)、[2、9、12 号楼店面](src/mingde_shops.inl)按补拍细化。[慎思园](src/fieldwork.inl)粉砖照片未拍到门牌，先以 S5 表现                                                          |
| 格致园                                                    | 依文字描述按至善园原型适配 G1 至 G3，G3 使用双翼组合。修正 G1、G2 底面重叠，现场朝向、层数和入口待确认                                                                                                                     |
| 东门片区与 GOGO 商圈                                       | 依据 2027-01-01 东门及周边实拍：围栏贴明德园东墙、至善园北墙和东墙，三条道路移至围栏外。2027-01-02 第三轮后按反馈把东门改到明德东侧围栏、拐角 C 北约 17.3 米处：门洞沿南北向、正面朝东，出门即明德路，斜对 GOGO 西端与南侧停车场；原拐角 C 补回连续围栏，进校坡道与门内广场改为东西向（西低东高，0.8 米台地、22 米红砖内坡），门卫室贴南柱，门外 3.2 米 1:4 灰铺坡道下到明德路人行道。2027-01-02 在 GOGO 主楼南侧加建地面停车场：主楼与翼楼整体北退 13 米，楼前依次为 5.8 米车行通道、5.3 米垂直车位（32 位）和 1.9 米楼前人行道，正门留 14 米斑马线过街，东段设一进一出道闸与蓝色 P / 汽车出入口 / 无障碍停车位指示牌，并停放 16 辆车。随后按 170009 / 170131 / 171501 实拍重做 GOGO 一期立面，自西向东为 YBOX KTV / BANANA FUN HOTEL 新翼酒店楼、绿玻璃裙楼与屋顶「2027 咩都OK」卡通大牌、M 标橙墙与粉紫卡通主入口（金框 LED 屏、门廊 GOGO）、深色大跨雨棚与檐口彩色 GOGO + 蓝竖「新天地」、两块蓝色哈尔斯饮料广告牌；广告与卡通美陈用彩色板、贴片和可读文字简化表达。2027-01-02 再按 OSM 实测补全 GOGO 完整体量：一期进深由 32 米扩至 73 米、二期由 38 米扩至 59 米，中间 z 104–112 加 8 米宽玻璃「西街」连廊；体量内做两个带玻璃天窗的天井中庭、一条 8 米宽玻璃拱顶室内街，屋顶设停车场、设备机房与女儿墙，四周立面延续米黄条砖 + 底层玻璃商铺，把红框内原草地树林整片填成建筑。[进校坡道](docs/atelier/eastgate-approach.jpg) · [门区正面](docs/atelier/eastgate-threshold.jpg) · [朝东门楼正面](docs/atelier/eastgate-front.jpg) · [北面商圈](docs/atelier/eastgate-north.jpg) · [东边马路断面](docs/atelier/eastgate-east.jpg) · [明德东侧围栏](docs/atelier/eastgate-mingde.jpg) · [GOGO 南侧停车场](docs/atelier/gogo-parking.jpg) · [GOGO 完整体量鸟瞰](docs/atelier/gogo-aerial.jpg) |
| 公共空间                                                  | [中心花坛与步道](src/details.inl)、[绿化](src/arbor.inl)、[共享单车](tools/atelier/bicycle.py)、停车带、路灯、沿街树池。场地树木统计为 845 棵，楼体网格内的天井棕榈另计。视频中的[下穿道和周边](src/perimeter.inl)用作环境延伸 |

[平面底图](docs/atelier/Campus-Atlas.svg)按校方地图估读，北向上，底图像素 (1360, 979) 为原点，像素间距约 1.55 米。OpenGL 中 +X 朝东，+Z 朝南，+Y 朝上。清单里的高度取模型顶点最大 Y，含屋面设备。普通楼的包络与实际凹口、挑檐或楼梯会有差别。M11、Z11 的底面拐点见 [halls.csv](data/halls.csv)，其余位置、尺寸、层数见 [buildings.csv](data/buildings.csv)。

第三批补拍有 5 段视频，另有前两批现场照片合并去重为 43 张，另有 `IMG_8637.MOV` 及约 93 秒的补拍视频、现场说明。按 [references.csv](data/references.csv) 逐栋区分精建、实拍局部、类型复用和文字推定。未确认的地块不新增楼号，慎思园仅列 S5 至 S10。绿地填充不代表现场施工结论。屋面、遮挡处、楼高与外围为近似复原，外围体块不参与四园编号和拾取。打包时保留资料索引与程序渲染，不包含现场原片。

新增 [餐厅建模](tools/atelier/dining.py)、[宿舍天井](src/atrium.inl) 与 [东门片区](src/eastgate.hpp)（几何见 [threshold.inl](src/threshold.inl)）。运行时以 [楼层高度](src/scene.cpp) 及 [室内材质与照明](src/shaders.hpp) 配合楼板和灯具。建模依据见第三批机位清单。本页旧版影片分镜和四园总平面仍沿用原有路线和楼号。

## 从源码构建

在 Windows x64 及 Visual Studio 的「使用 C++ 的桌面开发」环境下执行，需 CMake 3.20 或更新版本。打开开发者 PowerShell，切到含 `CMakeLists.txt` 的目录。离线源码包内的 `downloads/` 应保留原状，CMake 自动解压并校验 SHA-256。若没有这三个压缩包，首次配置会从 GitHub 获取 GLFW 3.3.8、Dear ImGui 1.90.4 和 GLM 0.9.9.8。

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target Campus --parallel 1
ctest --test-dir build -C Release --output-on-failure
.\build\Release\Campus.exe
```

GLAD 来自 GLFW 源码包。构建会把资产复制到可执行文件一侧。更改两个几何 CSV 后重新构建，改动食堂轮廓时还要同步重烘对应 Blender 模型。CTest 需要真实图形上下文，检查会在 `build/` 中写出图片、CSV、`check.txt`，不会改写 `docs/atelier/` 内的演示记录。

## 渲染与测试结果

| 技术                              | 实现与核验                                                                                                                                                                                                  |
| --------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [场景与分级](src/scene.cpp)        | 建筑跨入细节范围为 155 米，退出为 173 米。树木等物件为 115 / 133 米。重点楼使用两套建模网格，树冠试验用 [QEM](src/simplify.hpp) 把 80 面采样网格减到 20 面                                                   |
| [实时绘制](src/renderer.cpp)       | 视锥剔除，4096² 光源深度图、PCF 阴影、4× MSAA、动态环境反射。顶点及索引缓冲合计 779,524,968 字节，原始顶点流 1,031,426,208 字节                                                                           |
| [GLSL](src/shaders.hpp)            | 法线贴图、砖缝和路缘磨损、玻璃视差、叶片随风、双边滤波的屏幕空间环境光遮蔽、云层、暮色及夜灯。窗后景深用着色模拟                                                                                            |
| [拾取与操作](src/main.cpp)         | 以深度测试和 R32UI 缓冲读取楼栋 ID。32 个编号与背景、64 个建筑机位、两座食堂 42 个中心拾取、15 个补拍视角、7 个视频视角及 6 个周边视角通过检查                                                              |
| [建筑几何](src/geometry_audit.hpp) | [496 对编号底面](docs/fieldwork3/footprint-gaps.csv)无重叠。核对 18 条道路。再将食堂低位三角形投影到地面检查[两套网格与路面的间距](docs/fieldwork3/hall-geometry.csv)，M11 最小约 0.59 米，Z11 最小约 0.49 米 |

**实测环境**　NVIDIA GeForce RTX 4060 Laptop GPU，1440 × 900，垂直同步关闭。固定路线、相同起始时钟，两组均预热 6 帧，再计时 90 帧。三角面只计主画面，时间含场景、阴影、环境更新及后处理，排除 UI、交换缓冲与文件写入。

| [原始记录](docs/fieldwork3/benchmark.csv) | 平均每帧三角面 | 平均帧时间 |
| ---------------------------------------- | -------------: | ---------: |
| 关闭 LOD                                 |      4,425,947 |   12.65 ms |
| 开启 LOD                                 |      1,013,772 |    8.77 ms |
| 减少                                     |          77.1% |      30.7% |

视频中固定机位的瞬时面数会与巡游均值不同，耗时取决于硬件及后台负载。输入回归通过模拟鼠标与 ImGui 事件完成，未覆盖所有实体鼠标和触控板。几何核验不覆盖每株植物、停车位及全部附属构件。

## 重新制作模型与演示资料

下列步骤只在需要修改或重新导出时执行。在源码目录打开 PowerShell，`Campus.exe` 是 Windows 图形程序，因此用 `Start-Process -Wait` 等待每一步完成。导出会写入当前工作目录的对应子目录，重复运行时先备份手改的同名文件。不同模式请分开执行。

### 1. 重点建筑与单车

使用 Blender 4.3.2、系统中文字体（黑体、微软雅黑粗体或 Noto Sans CJK Bold）以及安装了 `assimp_py==1.1.0` 的 Python。Blender 调用自身的 Python，打包工具则运行在独立的 Python 环境。若希望保留原版，先将 `assets/atelier.mesh` 另存。

```powershell
blender --background --factory-startup --disable-autoexec --python-exit-code 4 -P tools/atelier/build.py -- out/atelier
python -m pip install assimp_py==1.1.0
python tools/atelier/pack.py out/atelier assets/atelier.mesh
cmake --build build --config Release --target Campus --parallel 1
```

[制作脚本](tools/atelier/build.py)按各楼自身原点先输出 Y 向上的 OBJ / MTL，再将两楼放到独立观看位置。Blender 内近景集合以 `_near` 结尾，远景 `_far` 默认隐藏。查看远景前先关掉同名近景，避免重合。若直接编辑工作室文件，导出前需还原布展位移，M11、Z11、Bike 的位移依次为 (−63, 0, 0)、(74, 0, 0)、(0, −48, 0) 米。保持材质名、Y 向上及本地原点，分别导出六套网格至干净目录。

[打包脚本](tools/atelier/pack.py)用 Assimp 三角化、合并同属性顶点和生成缺失法线，剔除退化三角形并检查尺寸。[C++ 读取器](src/atelier.hpp)验证文件头、材质、顶点和索引，再按底图位置装配。运行时不依赖 Assimp 或 Blender。

### 2. 校园总模型、单体、边界图

```powershell
$exe = (Resolve-Path '.\build\Release\Campus.exe').Path
foreach ($mode in @('--model','--study','--check','--plates')) {
    $p = Start-Process -FilePath $exe -ArgumentList $mode -Wait -PassThru -WindowStyle Hidden
    if ($p.ExitCode -ne 0) { throw "Export failed $mode" }
}
blender --background --factory-startup --disable-autoexec --python-exit-code 4 -P tools/atelier/campus.py -- dcc out/Campus-District.blend
python tools/atlas.py . out --png
```

- `--model` 导出中间几何和字形贴图。[campus.py](tools/atelier/campus.py) 建立四园编辑文件。Blender 坐标向东 +X、向北 +Y、高度 +Z，单位为米。32 栋楼按园区分组，公共空间保留，周边远景省略，88 棵近景树保留高精度枝干，891 棵使用远景网格，另有 7 棵独立建模的棕榈。实体模式用简化树冠，渲染使用已打包贴图。材质与光照适配 Cycles，最终效果看 OpenGL 程序。
- `--study` 输出 11 组单体或场地 OBJ / MTL 和枝叶贴图。通用格式用于检查形体，无法完整表达实时招牌、视差窗景和程序材质。
- `--check` 生成验收截图、核验日志及测量 CSV。运行 [atlas.py](tools/atlas.py) 必须指定这组文件的目录。默认只需 Python 标准库即可生成 SVG 和清单。加 `--png` 要求 ImageMagick 7 的 `magick`，会同时读取已有食堂效果图。
- `--proof` 或 `--plates` 输出 83 幅 1440 × 900 预览或 3840 × 2160 成图，均写入 `plates/`。后者用于正式出版。`--map` 另输出带拍摄方向的 `Photo-Map` 导览图。
- 如需同机位网格图，执行 `blender -b --factory-startup --disable-autoexec out/atelier/Campus-Atelier.blend --python-exit-code 4 -P tools/atelier/compare.py -- out/lines`。

### 3. 打开或验证 Blender 文件

两份文件均在 Blender 4.3.2 中制作。按小键盘 0 进入相机视图，左右方向键切换静态机位，F12 渲染当前视角。时间线一帧对应一个视角。四园总模型有 24 个机位，第 12 至 17 帧为本次补拍视角，包含与食堂、外廊、骑楼相适应的光照设置。工作室文件有 13 个机位。总模型第 18 至 22 帧和工作室第 7 至 11 帧展示三饭楼梯及楼上公共空间。总模型第 23、24 帧和工作室第 12、13 帧可查看西门与回收区。没有需要启用的内嵌 Python 脚本。

选中总模型中的楼体，在物体自定义属性查看楼号、用途、估计层数和实拍索引。[Blender 材质节点](tools/atelier/finishes.py)保留砖缝比例、玻璃后景和遮阳帘，渲染时自动启用字形贴图和树叶。单体工作室的外观使用程序节点，工作室坐标已分开展示。

[验证脚本](tools/atelier/validate.py)重新打开文件后检查网格、几何硬边、外部依赖、相机标记及模型范围，并为各个视角输出小样。为了便于复核，控制台返回码非零时停止并打印出错项。

```powershell
blender -b --factory-startup --disable-autoexec out/atelier/Campus-Atelier.blend --python-exit-code 4 -P tools/atelier/validate.py -- out/check-halls
blender -b --factory-startup --disable-autoexec out/Campus-District.blend --python-exit-code 4 -P tools/atelier/validate.py -- out/check-campus
```

### 4. 漫游影片

程序生成 31 个镜头、3,246 帧 2560 × 1440 JPEG，建议预留 10 GB 以上可用空间。可先将 `--film` 改为 `--storyboard`，在 `board/` 查看每段五张抽样图。正式编码使用带 libass 和 libx264 的 FFmpeg。成片为 108.2 秒、1920 × 1080、30 fps、无声，中文说明由 [film.py](tools/atelier/film.py) 按 [镜头表](src/film.inl) 生成。

```powershell
$p = Start-Process -FilePath .\build\Release\Campus.exe -ArgumentList '--film' -WindowStyle Hidden -Wait -PassThru
if ($p.ExitCode -ne 0) { throw 'Film rendering failed' }
python tools/atelier/film.py film Campus-Atelier.mp4
```

片中从 01:23 起依次展示 M11 拾取、定点阴影对照、切换两级网格。分镜和每帧实测状态见 `film/shots.csv`、`film/metrics.csv`。
