# Diablo Edit2

Diablo II Character editor.

Tested in 1.09, 1.10, 1.13, Diablo II: Resurrected (PTR 2.4/2.5/2.6), Diablo II: Resurrected 3.2.92777 (Reign of the Warlock).

This is a fork of [daidodo/diablo_edit](https://github.com/daidodo/diablo_edit), with full support for D2R **3.2.92777** (Reign of the Warlock / 术士降临, save version `0x69`), including the Warlock class, 33 new items, real Grimoire icons and a much safer save path. Tool version continues upstream numbering: **v0.34 RotW** (upstream latest is v0.33).

### Screenshots

![1](docs/screenshots/g1.png)
![2](docs/screenshots/g2.png)
![3](docs/screenshots/g3.png)
![4](docs/screenshots/g4.png)
![5](docs/screenshots/g5.png)
![6](docs/screenshots/g6.png)

### Download

Ready-to-run builds are published on the [Releases page](https://github.com/justfun666/Diablo2_Resurrected_Edit/releases). Download the zip, extract all files into one folder, and run `Diablo.Edit2.exe`. Keep the four `.dat` files next to the exe.

## 🌟 Star History

[![Star History Chart](https://api.star-history.com/svg?repos=justfun666/Diablo2_Resurrected_Edit&type=Date)](https://star-history.com/#justfun666/Diablo2_Resurrected_Edit&Date)

---

## 支持版本

| 版本 | 存档版本 | 状态 |
|---|---|---|
| D2R 3.2.92777（Reign of the Warlock，术士降临） | `0x69` / 105 | 本分支新增并重点验证 |
| D2R PTR 2.5 / 2.6 | `0x63` | 继承自上游 |
| D2R PTR 2.4 | `0x62` | 继承自上游 |
| D2R 初版 | `0x61` | 继承自上游 |
| 1.09 / 1.10 / 1.13 | 经典版本 | 继承自上游 |

游戏内看到的版本号 `3.2.92777` 见截图 g1（启动画面右下角）。术士职业索引为 `7`，语言库原本只有 `0~6` 七个职业名，这分支专门做了兼容。

## 主要改进

### 1. 完整支持 `0x69`（3.2 术士版）存档

- 识别 `0x69` 并在 UI 上显示为 `3.2 RotW`。
- 按 3.2 的新布局读写存档头：删除 `Name[16]` 字段（不消费任何字节）、新增两段未知数据块、强制读写雇佣兵/傀儡段；尾部恶魔契约段按原始字节保存，避免破坏游戏的新字段。
- 逐位对齐物品流：simple 物品的 1 bit 孔数、`isc` 的 8 bit 填充、非 simple 才有 `bHasRand`、耐久后的 1 bit、所有物品共有的 `chest_stackable`（1 bit + 8 bit 数量）。
- 未修改存档的读→写往返结果与原始文件**字节完全一致**。

### 2. 术士职业不再写坏存档

- 职业 `7`（术士）不再让下拉框 `SetCurSel` 失败；下拉框自动补充 `术士 (Warlock)` 项。
- `GetCurSel() == -1` 时保留原职业，而不是把 `0xFF` 写进 `charClass` —— 这是此前"编辑后进不了游戏 / 人物列表名字丢失"的真正原因。
- 等级/经验对照表索引、难度/幕下拉框都做了越界保护。

### 3. 33 件 RotW 新物品

上游 `itemdata.txt` 缺少 33 件新物品，导致 `(cd)/(w8) 不能识别的物品代码`、位流错位或直接导入失败。本分支在运行时注入元数据：

- 15 件术士典籍盾 `wa1`~`waf`（Old Book / Tome / Codex / Compendium / Grimoire 及扩展、精英版）
- 5 件世界石碎片 `xa1`~`xa5`
- 5 件召唤材料 `ua1`~`ua5`、6 件升级材料 `um1`~`um6`
- `cs2`（Crafted Sunder Charm）、`cjw`（Colossal Jewel）

15 件典籍盾使用了从 maxroll D2 Planner 获取的**游戏内真实图标**（5 张图按书种覆盖 3 个品质档），不再是"拿盾牌图代替"。

### 4. 物品页与悬浮窗

- 修复 `m_bNotShowItemInfoDlg` / `m_hCursor` 未初始化导致悬浮窗随机不显示的问题。
- 新物品没有语言库词条（`NameIndex=0`），悬浮窗原会显示成语言库第 0 项 `Elixir`；现在统一走 `CD2Item::BaseName()`：内置名 → 语言库 → 物品码兜底。

### 5. 稳定性与存档安全网

- MFC 的 `CFileException` 是**以指针抛出**的，原来只 `catch(const CString&)`，任何读写失败都会逃出消息处理函数并闪退。现在读写、保存全流程都做了异常兜底，并给出可读的错误提示。
- 连点保存使用重入保护；只读文件保存前自动去掉只读属性。
- 保存改为"写临时文件 → 回读校验职业/等级/名字/物品数 → 原子覆盖"，校验不过就放弃覆盖原档。
- 保留存档原有的 `bDisabled` 位；删除会把 0 孔物品改成 1 孔的旧 hack；装备格保留原始 `col/row`，避免无意义的字节变化。
- 修复所有下拉框高度为 12~15 DLU 导致"展开后一片空白"的问题。

完整技术细节见 [CHANGELOG.md](CHANGELOG.md) 和 [docs/TECHNICAL.md](docs/TECHNICAL.md)。

## 构建

需要 Visual Studio 2017+（含 MFC）与 Windows 10 SDK。原 `.sln` 仍可使用；本分支另外提供一个不依赖 MSBuild 的 x64 直编脚本：

```bat
python tools\build.py
```

输出目录默认是仓库根的 `build/`，包含 `Diablo.Edit2.rotw.exe`、4 个 `.dat` 和若干 headless 验证程序。可通过环境变量覆盖工具链路径：

```bat
set VC=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207
set WindowsSdkDir=C:\Program Files (x86)\Windows Kits\10
set WindowsSDKVersion=10.0.26100.0
set D2E_OUT=D:\d2e-build
python tools\build.py
```

**运行时必须把 `itemdata.dat`、`language.dat`、`new.dat`、`property.dat` 与 exe 放在同一目录。**

## 验证

```bat
build\verify_parser.exe path\to\save.d2s
build\ui_probe.exe path\to\save.d2s
build\newitems_probe.exe path\to\save.d2s path\to\out.d2s
```

`verify_parser` 会解析、打印所有物品、写出 `.rt` 再回读比对；`ui_probe` 检查每件物品的名称和位图资源；`newitems_probe` 会生成包含全部 33 件新物品的存档，供第三方解析器（`d2s`）回读验证。

本分支的验收结果：原档往返字节完全一致；33 件新物品造档后第三方解析器可完整读出 60 件物品；15 件典籍图标资源全部加载成功。

## 来源与致谢

- 原项目：[daidodo/diablo_edit](https://github.com/daidodo/diablo_edit)，MIT License，Copyright (c) 2020 DoZerg。本分支的所有修改均基于该项目。
- 存档格式参考：[prowner/d2s](https://github.com/prowner/d2s)（npm `@d2runewizard/d2s`），其 105 / `0x69` 常量库与 `items.ts` 是逆向 3.2 位流的主要依据。
- 图标来源：maxroll D2 Planner 的 Grimoire 图标资源；详见 [THIRD_PARTY.md](THIRD_PARTY.md)。
- 测试数据与交叉验证：d2emu 生成的 0x69 角色与 `.d2i` 单件装备。

## License

继承上游 **MIT License**（见 [LICENSE](LICENSE)）。第三方图标与参考数据不适用于该许可证，详情见 [THIRD_PARTY.md](THIRD_PARTY.md)。
