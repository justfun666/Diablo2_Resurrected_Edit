# 0x69 / RotW 存档格式备忘

本文记录本分支对 `Diablo II: Resurrected 3.2.92777` 存档格式（`0x69`，常量版本 105）的逆向结论，供后续维护使用。所有结论都经过编辑器自身与第三方解析器 `@d2runewizard/d2s` 的双向交叉验证。

## 1. 存档头差异（`CD2S_Struct`）

| 位置 / 字段 | `0x63` 及以前 | `0x69` RotW |
|---|---|---|
| `0x14` `Name[16]` | 存在 | **整段删除**，读写时一个字节都不消费 |
| `charType` | `0x24` | `0x14` |
| `unkown7` 之后 | — | 新增 `unkown7RotW[0x30]` |
| `NamePTR` | `0x10B` | `0x12B` |
| `unkown8` 之后 | — | 新增 `unkown8RotW[0x24]` |
| `QuestInfo` | `0x14F` | `0x193`（净 +0x44） |
| Quest 之后各段 | — | 与 `0x63` 完全一致 |
| 雇佣兵 / 傀儡 | 仅 `isExpansion()` | `0x69` 强制读写 |
| 恶魔契约尾段 | — | 作为原始字节 `rotwDemonTail` 保存后原样写回 |

CRC 算法未变：`size` 字段写文件长度，`checksum` 先清零；`c = 0; for b in data: if c & 0x80000000: b += 1; c = (b + 2*c) & 0xFFFFFFFF`。

> 坑：最初把"删除 `Name[16]`"实现成"读 16 字节 dummy"，导致整体右移 `0x10`、quest magic 校验失败。必须是**不消费任何字节**。

## 2. 物品流差异（`CItemInfo` / `CTypeSpecificInfo`）

| 差异 | 位置 | 处理 |
|---|---|---|
| simple 物品孔数 | Huffman code 后 | `0x69` 的 simple 物品也有 1 bit socket-count；漏读会让后续所有物品错位（例如 Stamina Potion 变成 `  cd`） |
| `bHasRand` | simple 物品 | 只对非 simple 读取；权威库 `timestamp` 也只在非 simple 存在 |
| `isc` 填充 | simple 尾部 | 1 bit 孔数 + 7 bit 填充 = 8 bit；写出必须按版本无条件执行 |
| durability 后 1 bit | 非 simple，耐久之后 | `rotwDurBit`，写入对称 |
| `chest_stackable` | **所有物品**结尾 | 1 bit；置位时再读 8 bit 数量。原来只在非 simple 读，共享仓库的宝石/药水会错位 |

位流对齐方法：给权威库 `items.js` 的 `readItem` 插桩，用 `D2TRACE` 打印每件物品的 `start/end/simple/chest`；给编辑器加 `D2ITEM_DEBUG=1`，打印 `[item] bit=...` 与 `[end] endbit=...`。编辑器的 bit 值等于权威库 `start + 53`（27 flags + 8 iUNKNOWN_09 + 18 loc）。两边 `end` 对不上就是漏读/多读。

注意：权威库的 `BitReader` 是 **LSB-first**，手写脚本若按 MSB-first 读会得到完全不同的值。

## 3. 33 件新物品元数据

运行时在 `ReadItemRes()` 末尾从同类物品克隆结构并覆盖字段。

| 物品码 | 数量 | 克隆源 | 关键字段 |
|---|---|---|---|
| `wa1`~`waf` | 15 | `buc `（Buckler） | `HasDef=TRUE`, `HasDur=TRUE`, `Equip=4`, 2x2 |
| `xa1`~`xa5` | 5 | `toa ` | 1x1，无防御/耐久 |
| `ua1`~`ua5` | 5 | `jew ` | 1x2，无防御/耐久 |
| `um1`~`um6` | 6 | `jew ` | 1x1，无防御/耐久 |
| `cs2` | 1 | `cm3 ` | 1x3，`IsCharm=FALSE` |
| `cjw` | 1 | `jew ` | 1x1，`IsGem=TRUE` |

必须保持不变的实现细节：

- `Range = ((w & 0xF) << 4) | (h & 0xF)`，不是十进制。
- 内置名存在 `static std::deque<CStringW>` 中；`deque` 扩容时元素地址稳定，`vector` 不行。
- `cs2` 的 `IsCharm` 为 `FALSE`：`bCharm` 的 12 bit 只在 `iQuality == 2 (normal)` 分支存在，多写会让第三方解析器错位。
- 所有新物品 `iPadBits = 0`、`iPad = 0`，避免读未经验证的填充位。

## 4. 图标接入

编辑器的资源 ID 换算：`pic = IDB_BITMAP0 + PicIndex`，其中 `IDB_BITMAP0` 的宏值是 `149`。因此 `PicIndex = pic - 149`。

5 张 RotW 真图来自 maxroll D2 Planner：

| 资源 | 宏值 | PicIndex | 覆盖物品 |
|---|---|---|---|
| `IDB_BITMAP323` RotW_OldBook | 478 | 329 | `wa1` / `wa6` / `wab` |
| `IDB_BITMAP324` RotW_Tome | 479 | 330 | `wa2` / `wa7` / `wac` |
| `IDB_BITMAP325` RotW_Codex | 480 | 331 | `wa3` / `wa8` / `wad` |
| `IDB_BITMAP326` RotW_Compendium | 481 | 332 | `wa4` / `wa9` / `wae` |
| `IDB_BITMAP327` RotW_Grimoire | 482 | 333 | `wa5` / `waa` / `waf` |

游戏里三个品质档共用同一种书图，只有名字不同，所以 5 张图覆盖 15 件典籍。

转换流程：原图 100x100 RGBA WEBP → 缩放为 60x60 → 透明区合成黑色（编辑器用 `SRCCOPY`，不处理 alpha）→ 24-bit BMP。`DiabloEdit2.rc` 是 **UTF-16LE** 编码，追加资源必须先 `decode('utf-16-le')`、改文本后再 encode 回去，按字节匹配会失败。

> 坑：最初把 `PicIndex` 写成资源编号 `323`~`327`，实际应为 `329`~`333`，差 6，导致前两张图加载了错误的资源。

## 5. 存档安全机制

- `WriteD2sFile` 流程：写 `<path>.tmp` → `CD2S_Struct::ReadFile(tmp)` → 校验 `dwVersion / charClass / charLevel / name / 物品数` → `MoveFileEx(MOVEFILE_REPLACE_EXISTING)`。任一步失败都删除临时文件并放弃覆盖。
- MFC 的 `CFileException` 以指针抛出，所有读写路径都必须 `catch(CFileException*)` 并调用 `e->Delete()`；`catch(const CString&)` 接不住它。
- `OnFileSave` 用静态 `s_bSaving` 防连点重入；保存前清除目标文件只读属性。
- `GetCurSel() < 0` 一律保留原值，绝不把 `-1` 转成 `BYTE` 写入存档。
