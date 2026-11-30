# 更新记录（RotW 分支）

目标版本：**Diablo II: Resurrected 3.2.92777（Reign of the Warlock / 术士降临）**，存档版本 `0x69`。
基线：[daidodo/diablo_edit](https://github.com/daidodo/diablo_edit)。
版本号延续上游：上游最新为 `0.33`，本分支发布为 **`0.34 RotW`**。

---

## 0.34 RotW — 2026-11-30

- 版本号延续上游 `0.33`：About 对话框与 Windows 版本资源改为 `0.34 RotW`。
- README 改为与上游一致的版式，截图使用 g1~g6，新增 Releases 下载入口与 Star History。
- 新增 `tools/build.py` 与 6 个验证工具，公开构建不再依赖本机路径。
- 清理生产代码里的本机调试残留（`--selftest`、`open_debug.log`、`upd.log`）。
- 强化 `.gitignore`，避免角色存档与个人备份被误提交。

## 2026-11-28 — 3.2 存档格式适配

### 新增

- `D2Version.h` 增加 `IsRotW(version) = version >= 0x69`，`0x69` 加入合法版本列表；基本信息页显示 `3.2 RotW`。
- 按 3.2 新布局读写存档头：
  - `0x14` 处的 legacy `Name[16]` **整段删除**（不消费任何字节）；
  - `unkown7` 之后插入 `0x30` 字节、`unkown8` 之后插入 `0x24` 字节；
  - 强制读写雇佣兵与傀儡段（即使非专家模式）；
  - 尾部恶魔契约段作为原始字节整体保存，避免破坏游戏新增字段。
- 属性元数据增加越界保护，避免 RotW 新 property id 越界崩溃。

### 修复

- 物品流相对 `0x63` 的四处差异：
  1. `isc`（鉴定卷轴）在 simple 物品后多 8 bit 填充（1 bit 孔数 + 7 bit 填充）；
  2. 非 simple 物品耐久后多 1 bit unknown；
  3. 所有物品（含 simple）结尾都有 `chest_stackable`（1 bit + 置位时 8 bit 数量）；
  4. simple 物品**不读** `bHasRand`，D2R 的 simple 物品改读 1 bit 孔数。
- 写出对称性：上述位按存档版本无条件写回，从 `0x63` 的 `.d2i` 导入的物品也不会错位。
- 删除上游 `if (iSocket < 1) iSocket = 1` 的 hack，它把"标记有孔但孔数为 0"的物品改成 1 孔，保存时篡改存档。
- `bDisabled` 不再被强制重置为 `FALSE`，保留原值。
- `DecodeCharName` 增加 `maxLen`，避免名字域缺少结尾 0 时越界读；名字写入留 1 字节给终止符。
- `String(index)` 越界返回空串，`SectionToIndex()` 越界返回 `UINT(-1)`，不再串到相邻语言段。

### 验证

- 6 个角色存档（`0x69` 24/117/111 件、`0x63` 115/49/26 件）全部解析成功，读→写往返 **0 字节差异**。
- 第三方解析器 `@d2runewizard/d2s` 可完整读出编辑后的 0x69 存档。

---

## 2026-11-28 — 术士职业与保存安全

### 修复

- **游戏里人物消失 / 名字变成乱码 / 进不了游戏**：根因是术士 `charClass=7` 超出语言库 7 个职业名，`SetCurSel(7)` 失败 → `GetCurSel()` 返回 `-1` → 保存时把 `0xFF` 写进 `charClass`。现在下拉框自动补充 `术士 (Warlock)`，且 `GetCurSel() < 0` 时保留原职业。
- 等级/经验对照表下拉项索引比等级小 1，修正 `SetCurSel`。
- 难度/幕下拉框取不到有效索引时退回安全值，避免 `Town[-1]` 越界写。
- 下拉框资源高度从 12~15 DLU 改为 70~200 DLU，解决"展开后空白"。
- 保存改为临时文件 + 回读校验 + `MoveFileEx` 原子覆盖；只读目标文件保存前自动去掉只读属性。
- 所有文件读写补 `catch(CFileException*) / catch(CException*) / catch(std::exception&) / catch(...)`，并增加全局 `ProcessWndProcException` 兜底，解决"打开不存在的文件或连点保存后程序直接消失"。
- `OnFileSave` 加重入保护。

### 验证

- 真实 GUI 连续保存 6 次全部成功；只读存档保存 3 次成功；打开不存在文件弹框提示而不闪退。

---

## 2026-11-29 — 33 件新物品、悬浮窗与真实图标

### 新增

- 在 `ReadItemRes()` 末尾用数据驱动表注入 33 件 RotW 新物品元数据：
  - `wa1`~`waf`：15 件术士典籍盾（Old Book / Tome / Codex / Compendium / Grimoire × 3 品质档）；
  - `xa1`~`xa5`：世界石碎片；
  - `ua1`~`ua5`：Uber 召唤材料；
  - `um1`~`um6`：Uber 升级材料；
  - `cs2`：Crafted Sunder Charm；`cjw`：Colossal Jewel。
- `CItemMetaData::sBuiltinName` 与 `CD2Item::BaseName()`：语言库缺词条时用内置名，最后兜底物品码。
- 5 张游戏内真实典籍图标（`IDB_BITMAP323`~`327`）接入资源，15 件典籍按书种分别映射到正确图标。

### 修复

- 物品页悬浮窗随机不显示：`m_bNotShowItemInfoDlg`、`m_hCursor` 未初始化；构造函数补 `FALSE` 与 `IDC_ARROW`。
- 悬浮窗把 `NameIndex=0` 的新物品显示成语言库第 0 项 `Elixir`；统一改走 `BaseName()`。
- 注入元数据时踩到并修复的四个坑：
  1. `Range` 是 `(宽<<4)|高` 的 BCD 打包，写十进制 22 会被读成 1x6；
  2. `CA2W(...)` 返回临时对象，其指针不能存进 `sBuiltinName`，改用静态 `std::deque<CStringW>` 池；
  3. `cs2` 必须保持 `IsCharm=FALSE`，`bCharm` 的 12 bit 只在 normal 品质分支存在，多写会让第三方解析器错位；
  4. `wa*` 属 Any Armor（有防御与耐久）、`cjw` 是宝石、`xa*/ua*/um*` 无防御无耐久，不能照抄克隆源。
- 典籍盾最初继承 `buc `（Buckler）的 `PicIndex`，显示成盾牌；改为真实书本图标。`PicIndex = 资源ID - IDB_BITMAP0(149)`，新图正确索引为 `329`~`333`。
- 澄清一个此前的误判：`wa1` 的防御/耐久"与权威库不符"是假警报 —— 权威库的 `attribute_enhancer` 会用数据表覆盖位流真实值；关闭增强器后两者完全一致。

### 验证

- 15 件典籍图标资源全部加载成功（`missingPic=0`, `emptyName=0`）。
- 编辑器生成含 33 件新物品的存档后，第三方解析器完整读出 60 件物品。
- 悬浮窗 `wa1` 显示 `Old Book`、`wad` 显示 `Occult Codex`，属性完整。
- 原档读→写往返仍为字节完全一致。

---

## 已知限制

- 33 件新物品中，15 件典籍使用真实图标；另外 18 件（世界石碎片、Uber 材料、Colossal Jewel、Crafted Sunder Charm）仍沿用克隆源的近似图标。maxroll 图库中找到 4 张世界石碎片真图，尚未接入。
- 语言库 `language.dat` 没有 RotW 新词条，因此这些新物品在编辑器里显示内置英文名（如 `Occult Codex`），不是本地化名称。
- `PropertyName(188)` 在现有语言数据里含乱码字符，属上游数据问题，不影响存档位流。
- 命令行 `--open=<存档>` 可在启动时直接打开指定存档。
