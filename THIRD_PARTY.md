# 素材和依赖

## 场景与地图

楼栋位置、角度和路网按[中山大学计算机学院的东校园地图册](https://cse.sysu.edu.cn/article/1342)手工估读，外观参考项目自有的实拍、路线视频及文字记录。交付包不含原始地图、现场原片、音频或其他游戏的资产。门牌、店名和招牌用作校园建筑辨识。宿舍阳台的平铺参考图 `dorm.png` 和透明枝叶 `leaves.png` 是本项目已有的 AI 示意纹理，不能用来判断校园建筑原貌。

两栋食堂、共享单车用自编的 [Blender](https://www.blender.org/) 4.3.2 脚本生成，OBJ 经 [assimp_py](https://github.com/ranjian0/assimp_py) 1.1.0 调用 [Assimp](https://github.com/assimp/assimp) 离线导入，输出自有格式 `atelier.mesh`。街道小品使用 `street.mesh`。其余几何由 C++ 构建。Blender、Python、Assimp、ImageMagick 和 FFmpeg 只用于资产制作或导出，未随程序分发。作品册使用 Noto Sans SC 的嵌入子集。模型中的招牌使用转换后的网格或局部字形贴图，没有随包分发系统字体文件。

## Poly Haven

以下资源由 [Poly Haven](https://polyhaven.com/license) 以 CC0 提供。使用 1K JPG 颜色纹理与 OpenGL 法线纹理，以及 2K 线性 HDR 天空。文件在 assets 目录，运行时无需联网。

| 本地文件前缀 | 来源 |
|---|---|
| asphalt | [Asphalt 02](https://polyhaven.com/a/asphalt_02) |
| bark | [Bark Brown 01](https://polyhaven.com/a/bark_brown_01) |
| brick | [Brick Wall 001](https://polyhaven.com/a/brick_wall_001) |
| grass | [Grass Path 2](https://polyhaven.com/a/grass_path_2) |
| pavers | [Pavement 02](https://polyhaven.com/a/pavement_02) |
| stone | [Concrete Wall 008](https://polyhaven.com/a/concrete_wall_008) |
| sky.hdr | [Kloofendal 48d Partly Cloudy Pure Sky](https://polyhaven.com/a/kloofendal_48d_partly_cloudy_puresky) |

## 代码和字体

- 通过 [GLFW 3.3.8](https://github.com/glfw/glfw/tree/3.3.8) 引入窗口库、[GLAD](https://github.com/Dav1dde/glad) 生成的 OpenGL 加载器和 stb_image_write.h。
- [stb_image.h](https://github.com/nothings/stb) 随源码提供。两份 stb 头文件均采用其文末列出的公有领域选项。
- [Dear ImGui 1.90.4](https://github.com/ocornut/imgui/tree/v1.90.4) 负责界面，[GLM 0.9.9.8](https://github.com/g-truc/glm/tree/0.9.9.8) 负责向量和矩阵计算。
- 程序从系统读取微软雅黑或 Noto Sans CJK，未分发字体文件。

### GLFW

```text
Copyright (c) 2002-2006 Marcus Geelnard

Copyright (c) 2006-2019 Camilla Löwy

This software is provided 'as-is', without any express or implied
warranty. In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not
   claim that you wrote the original software. If you use this software
   in a product, an acknowledgment in the product documentation would
   be appreciated but is not required.

2. Altered source versions must be plainly marked as such, and must not
   be misrepresented as being the original software.

3. This notice may not be removed or altered from any source
   distribution.
```

### Dear ImGui

```text
The MIT License (MIT)

Copyright (c) 2014-2024 Omar Cornut

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### GLM

```text
================================================================================
OpenGL Mathematics (GLM)
--------------------------------------------------------------------------------
GLM is licensed under The Happy Bunny License or MIT License

================================================================================
The Happy Bunny License (Modified MIT License)
--------------------------------------------------------------------------------
Copyright (c) 2005 - G-Truc Creation

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

Restrictions:
 By making use of the Software for military purposes, you choose to make a
 Bunny unhappy.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

================================================================================
The MIT License
--------------------------------------------------------------------------------
Copyright (c) 2005 - G-Truc Creation

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
```
