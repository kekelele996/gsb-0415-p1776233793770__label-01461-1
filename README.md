# 3D Terrain Game

## 1 How to Run

**Windows (MinGW64):**
```bash
cd backend
mingw32-make
./backend.exe
```

**macOS / Linux:**
```bash
cd backend
make
./backend
```

依赖：需安装 GLFW3、GLEW。macOS 可用 `brew install glfw glew`。

---

## 2 Services

本仓库为单机 3D 游戏客户端，无后端服务。运行 `backend`（或 `backend.exe`）即启动游戏窗口，支持 WASD 移动、空格跳跃、Shift 奔跑、鼠标视角，ESC 退出。

---

## 3 测试账号

本游戏为单机本地运行，无需登录，无测试账号。

---

## 4 题目内容

写一个3D游戏
编译器:mingw64（gcc）
构建:mingw32-make
游戏：天空蓝色，地面绿色，有光照，GPU渲染，三角网格地形，柏林噪声高噪声低噪声生成地形，地形起伏参考现实，玩家WASD移动，空格跳跃，Shift奔跑，有物理引擎
条件：性能，专业，-Werror

---

## 项目介绍

本项目是一个使用 C 语言和 OpenGL 实现的 3D 地形游戏，遵循题目中的命名与构建规范，可执行文件名为 **backend**（Windows 下为 `backend.exe`）。

- **天空与地面**：天空为浅蓝色，地面为绿色，随高度有低谷深绿到山顶偏灰/雪的渐变，并带 Blinn-Phong 光照与距离雾化。
- **渲染**：OpenGL 3.3 Core、GPU 三角网格渲染，地形以 VAO/VBO/EBO 上传并绘制。
- **地形**：基于 Perlin 噪声的多层 FBM（高、中、低频率）生成，三角网格地形，起伏尺度参考现实（山丘、缓坡、细节凹凸）。
- **操作**：WASD 移动、空格跳跃、Shift 奔跑、鼠标控制视角；内置简单物理（重力、地面碰撞、跳跃）。
- **构建**：`-Werror -Wall -Wextra -Wpedantic`，零警告通过；Windows 使用 mingw64（gcc）与 `mingw32-make` 构建。

### 技术栈说明

| 类别 | 技术 |
|------|------|
| 语言 | C11 |
| 编译器 | MinGW64 (gcc) / Clang (macOS) |
| 构建工具 | mingw32-make / make |
| 图形 API | OpenGL 3.3 Core |
| 窗口与输入 | GLFW 3 |
| 扩展加载 | GLEW |
| 数学与渲染 | 自实现 vec3/mat4、透视/视图矩阵 |
| 地形生成 | Perlin 噪声 + FBM（多频层） |
| 光照 | Blinn-Phong（环境光 + 漫反射 + 高光） |

### 项目目录说明

```
label-01461/
├── .gitignore          # 仓库级忽略规则（构建产物、依赖、IDE、系统文件等）
├── README.md           # 本说明文档
└── backend/            # 后端（游戏）工程目录
    ├── Makefile        # 构建脚本，支持 Windows / macOS / Linux 自动检测
    ├── include/        # 头文件
    │   ├── mathlib.h   # 向量/矩阵、透视与视图矩阵
    │   ├── terrain.h   # Perlin 噪声与三角网格地形生成
    │   ├── renderer.h  # OpenGL Shader、GPU Mesh 上传与绘制
    │   ├── physics.h   # 重力、地面碰撞、跳跃
    │   └── player.h    # 第一人称控制器（WASD / 空格 / Shift / 鼠标）
    └── src/
        └── main.c      # 程序入口、主循环（初始化 → 输入 → 物理 → 渲染）
```

构建产物（如 `backend/backend`、`backend/backend.exe`、`backend/src/*.o`）已列入 `.gitignore`，不会提交到仓库。
