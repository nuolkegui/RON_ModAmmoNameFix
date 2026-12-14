# RoN_ModAmmoNameFix

[English](README.md) | 简体中文

一个用于 **Ready or Not** 的小型 UE4SS C++ MOD，用于恢复模组武器的弹药名称显示。

部分武器 MOD 会自带 `AmmoDataTable`（例如 `AmmoDataTableMODGUN`）并加入新的弹药行。游戏的配装和装备界面仍然在基础 `AmmoDataTable` 中查找名称，因此只存在于模组自带表中的行可能显示为空名。本 MOD 会在运行时把缺失的 `AmmoTypeData` 行复制到当前生效的基础表中，让游戏自己的界面能够解析并显示它们。

仓库：<https://github.com/nuolkegui/RoN_ModAmmoNameFix>

## 行为

| 情况 | 结果 |
|---|---|
| 模组弹药行在基础 `AmmoDataTable` 中缺失 | 该行被复制到基础表；名称会出现在配装界面和详细弹药界面 |
| 该行已存在于基础表中 | 保持不变 |
| 两个 MOD 定义了相同的行名 | 先遇到的来源表生效 |
| 来源表之后被修改 | 已注入的副本会从来源表刷新 |
| 某行的来源表被卸载 | 已注入的副本仍保留在基础表中 |
| 基础表被重置/清空 | 缺失的注入行会重新添加 |
| 没有加载任何模组弹药表 | 不做任何操作 |

本 MOD 不会写入磁盘，也不会修改任何 `.pak` 文件。

## 工作原理

每约 5 秒，MOD 会：

1. 找到当前生效的、名为 `AmmoDataTable` 的基础 `DataTable`。
2. 枚举所有已加载的、行结构为 `AmmoTypeData` 的 `DataTable` 对象。
3. 对基础表中缺失的每个行名，分配一份行数据副本并加入基础表的行映射。
4. 让已注入的行与其来源表保持同步。

行数据通过 `FMemory::Malloc` 和 `TMap::Add` 复制；只修改正在运行的游戏进程。行大小根据基础表的行结构计算。注入的行归基础表的行映射所有；当表被清空或销毁时，引擎会释放它们。本 MOD 不会自行释放。

因为 MOD 会在所有 MOD 和 PAK 加载完成后才运行，所以即使其他 MOD 替换了基础 `AmmoDataTable`（例如弹道大修），它也能工作。

## 为什么是运行时 MOD，而不是 PAK？

`.pak` 只能携带静态资源，不能运行代码。要通用地修复这个问题，需要在运行时读取每个已安装 MOD 的弹药表，并把缺失的行插入到当前加载的基础表中（而这张表可能被其他 MOD 替换）。因此本项目是 UE4SS C++ MOD，而不是 PAK。

## 环境要求

- Ready or Not (UE 5.3)
- [UE4SS v4.0.0](https://github.com/UE4SS-RE/RE-UE4SS/releases/download/v4.0.0/UE4SS_v4.0.0.zip)
- Windows

本 MOD 不依赖任何特定武器或弹药 MOD。

## 安装（玩家）

把 `RoN_ModAmmoNameFix` 文件夹复制到：

```
...\Ready Or Not\ReadyOrNot\Binaries\Win64\ue4ss\Mods\RoN_ModAmmoNameFix\
```

文件夹中应包含：

```
RoN_ModAmmoNameFix/
  enabled.txt
  dlls/main.dll
```

启动游戏。模组武器的表加载后，新弹药名称应在几秒内出现。

日志写入：

```
...\ReadyOrNot\Binaries\Win64\ModAmmoNameFix.log
```

日志会记录基础表和每一个注入的行。

## 卸载

从 `ue4ss\Mods\` 中删除 `RoN_ModAmmoNameFix` 文件夹即可。不会修改游戏目录中的任何文件。

## 注意事项与限制

- 基础表必须名为 `AmmoDataTable`，并使用 `AmmoTypeData` 行结构。
- 本构建使用的行映射偏移适用于当前 UE 5.3 的 Ready or Not 版本。未来的游戏更新可能需要更新该偏移。
- 本 MOD 只修复通过弹药数据表解析的名称。不以该查找为来源的 UI 文本不会被修改。
- 基础表中已存在的行永远不会被覆盖。
- 仅供单人 / 私人使用。

## 从源码构建

### 前置条件

- Visual Studio 2022 Build Tools（含 C++ 工作负载）或 VS 2022
- Windows 11 SDK (10.0.26100)
- UE4SS **v4.0.0** 源码，并已检出其 `deps/first/Unreal` 子模块（`UEPseudo`）。该子模块受 Epic 访问限制；需要一个关联了 Epic Games 账号的 GitHub 账号才能克隆它。
- UE4SS 头文件使用的第三方头文件：
  - `imgui` v1.92.1
  - `ImGuiColorTextEdit` v1.2.0
  - `IconFontCppHeaders`
  - `fmt` 11.2.0
  - `zydis` v4.1.1 + `zycore` 1.5.2
  - `PolyHook_2_0`（UE4SS 锁定的提交）

### 1. 生成 `UE4SS.lib`

本 MOD 链接游戏安装目录中的 `UE4SS.dll`。生成导入库：

```
dumpbin /exports UE4SS.dll > exports.txt
python tools\make_import_lib.py exports.txt UE4SS.def
lib /def:UE4SS.def /out:UE4SS.lib /machine:x64
```

（`dumpbin` 和 `lib` 随 VS Build Tools 提供。）

### 2. 编译

修改 `build.ps1` 顶部的路径，然后运行：

```
powershell -ExecutionPolicy Bypass -File build.ps1
```

脚本会调用 `vcvars64.bat`，将 `src/dllmain.cpp` 以及第三方检出的 `fmt` 源码文件 `src/format.cc` 编译为 `main.dll`，参数为 `/std:c++20 /MD /O2`。需要 `fmt` 源码是因为部分 UE4SS 头文件引用了 `fmt` 符号。

### 3. 打包

```
RoN_ModAmmoNameFix/
  enabled.txt        (空文件)
  dlls/main.dll
```

## 链接

- 源码：<https://github.com/nuolkegui/RoN_ModAmmoNameFix>
- 问题反馈：<https://github.com/nuolkegui/RoN_ModAmmoNameFix/issues>
- 作者：<https://github.com/nuolkegui>

## 法律声明

- 本仓库只包含原创源码。
- 不包含 UE4SS、UEPseudo、游戏资源或任何第三方 MOD 内容。
- Ready or Not 和 Unreal Engine 是其各自所有者的商标。本项目与其无关联，也未获其认可。

## AI 协助

本项目的部分内容是在人工指导下借助 AI 协助开发的。维护者审阅并测试了最终结果，并对收录内容做出了最终决定。

Parts of this project were developed with AI assistance under human direction. The maintainer reviewed and tested the final result and made all final decisions about what to include.

## 许可证

MIT — 见 [LICENSE](LICENSE)。
