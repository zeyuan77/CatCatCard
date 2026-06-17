# CatCatCard

CatCatCard 是一个基于 C++17 和 SFML 的桌面卡牌游戏项目。游戏以玩家对战 AI 为核心，包含普通数字牌模式、功能牌模式、主页、商店、规则页、角色/背景皮肤展示以及完整的资源渲染系统。

## 功能概览

- 普通模式：玩家和 AI 轮流出数字牌，将卡牌放置到不同颜色的杯子上并结算分数。
- 功能牌模式：在数字牌对战基础上加入功能牌阶段，支持兴奋、冻结、发财、缩小、变色、否决、拆除、破产、贪心、跳过、干扰、偷取等效果。
- AI 对手：包含普通数字牌决策和功能牌模式下的目标选择逻辑。
- 商店界面：支持角色皮肤和背景皮肤预览、切换和选择。
- 规则界面：提供普通规则、功能牌说明和分页浏览。
- 资源化界面：卡牌、杯子、角色、背景、按钮、数字、规则页等图片资源集中放在 `assets` 目录。

## 项目结构

```text
CatCatCard/
├── CMakeLists.txt              # CMake 构建配置
├── README.md                   # 项目说明文档
├── assets/                     # 游戏资源
│   ├── fonts/                  # 字体资源
│   └── images/                 # 背景、卡牌、角色、杯子、UI 等图片
├── include/                    # 头文件
│   ├── core/                   # 游戏主状态、常量、事件、配置、资源路径
│   ├── gameplay/               # 卡牌、牌堆、玩家、AI、规则、功能牌效果
│   └── systems/                # 输入、渲染、资源管理系统接口
├── src/                        # 游戏主流程和模式逻辑
├── gameplay/                   # 玩法实现
├── systems/                    # 输入、渲染、资源加载实现
├── debug/                      # 调试截图和调试素材
├── build/                      # 构建输出目录，通常不需要手动维护
└── build-local/                # 本地构建输出目录，通常不需要手动维护
```

## 核心模块说明

### 入口和主循环

- `src/main.cpp`：程序入口，创建 `Game` 对象并启动游戏。
- `src/Game.cpp`：游戏主循环，负责事件处理、状态更新、渲染分发、主页/商店/规则/游戏状态切换。
- `include/core/Game.h`：`Game` 类声明，集中管理窗口、输入、渲染、游戏数据、功能牌连锁状态和界面状态。

### 游戏状态

- `include/core/GameState.h`：定义主要状态枚举：
  - `AppState`：`Home`、`Shop`、`Rules`、`FunctionMode`、`Playing`
  - `RoundState`：回合进行、玩家胜利、AI 胜利、平局
  - `AdvancedPhase`：功能牌模式中的玩家功能牌阶段、玩家数字牌阶段、AI 功能牌阶段、AI 数字牌阶段
  - `ChainState`：功能牌响应、弃牌、查看手牌等等待状态
- `include/core/GameData.h`：保存当前对局数据，包括玩家、AI、牌堆、杯子、功能牌手牌、跳过状态和阶段状态。

### 普通模式

- `src/GameMode.cpp`：普通模式初始化、出牌、AI 回合、胜负判断等逻辑。
- `gameplay/Deck.cpp`：数字牌牌堆生成、洗牌、抽牌。
- `include/gameplay/Rules.h`：基础计分规则。卡牌颜色与杯子颜色相同按点数计分，放到白色杯子上按点数双倍计分，其他情况不得分。

### 功能牌模式

- `src/GameFunctionMode.cpp`：功能牌模式流程、阶段切换、功能牌选择和确认。
- `src/GameFunctionCombat.cpp`：功能牌战斗交互、目标选择、响应和连锁处理。
- `gameplay/FunctionCard.cpp`：功能牌定义、功能牌牌堆生成和抽取。
- `gameplay/FunctionEffect.cpp`：功能牌效果执行。
- `include/gameplay/FunctionCard.h`：功能牌类型和时机定义。
- `include/gameplay/FunctionEffect.h`：功能牌效果上下文和输出结构。

### AI

- `include/gameplay/AI.h`
- `gameplay/AI.cpp`

AI 模块负责根据当前手牌、杯子状态和功能牌状态选择出牌、选择功能牌目标，以及判断是否响应对方功能牌。

### 输入系统

- `include/systems/InputSystem.h`
- `systems/InputSystem.cpp`

输入系统将 SFML 鼠标/键盘事件转换为统一的 `InputCommand`，再由 `Game` 根据当前 `AppState` 分发到主页、商店、规则页、普通模式或功能牌模式。

### 渲染系统

- `include/systems/RenderSystem.h`
- `systems/RenderSystem.cpp`
- `systems/RenderSystemHome.cpp`
- `systems/RenderSystemShop.cpp`
- `systems/RenderSystemTable.cpp`
- `systems/RenderSystemCards.cpp`
- `systems/RenderSystemUI.cpp`

渲染系统按界面拆分实现，负责主页、商店、规则页、桌面、手牌、杯子、角色、功能牌、按钮、暂停层、结算层等所有可视内容。

### 资源管理

- `include/systems/ResourceManager.h`
- `systems/ResourceManager.cpp`
- `include/core/AssetPath.h`

资源路径通过编译宏 `CATCATCARD_ASSET_DIR` 指向项目内的 `assets` 目录。CMake 已经在 `CMakeLists.txt` 中自动定义该宏：

```cmake
target_compile_definitions(CatCatCard PRIVATE CATCATCARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
```

因此运行时通常不需要把资源复制到 exe 旁边，只要源码目录中的 `assets` 仍然存在即可。

## 环境要求

- Windows
- CMake 3.28 或更高版本
- 支持 C++17 的编译器
  - 当前 `.vscode/c_cpp_properties.json` 使用的是 `D:/minGW/mingw64/bin/c++.exe`
- SFML

SFML 可以从 [SFML 官网](https://www.sfml-dev.org/) 或其官方源码仓库获取，也可以使用已经下载到本地的 SFML 源码。本项目通过 CMake 接入 SFML，实际使用时需要保证 CMake 能定位到 SFML 源码或已经安装好的 SFML 开发环境。

## 编译运行

以下命令均在项目根目录执行：

```powershell
cd F:\myGame\CatCatCard
```

### 使用 MinGW 构建

```powershell
cmake -S . -B build-local -G "MinGW Makefiles"
cmake --build build-local --target CatCatCard -j
```

运行游戏：

```powershell
.\build-local\bin\CatCatCard.exe
```

## 构建目标

`CMakeLists.txt` 中的主游戏目标为 `CatCatCard`。

## 常见问题

### 1. CMake 找不到 SFML

可以从 SFML 官网/官方仓库获取源码，也可以使用自己已有的本地 SFML 源码。准备好后，需要在 CMake 配置中指向该源码路径，或改为使用本机已安装的 SFML 开发库。

### 2. 程序启动后资源不显示

确认 `assets` 目录仍在项目根目录下，并且编译时使用的是当前项目路径。资源目录通过 `CATCATCARD_ASSET_DIR` 写入程序，如果移动了源码目录，建议重新执行 CMake 配置和编译。

### 3. CMake 配置卡住或失败

优先检查：

- SFML 源码或开发库是否已经准备好，并且 CMake 是否能正确定位。
- 构建目录是否被旧进程占用。

必要时可以删除旧构建目录后重新配置：

```powershell
Remove-Item -Recurse -Force .\build-local
cmake -S . -B build-local -G "MinGW Makefiles"
```
