# 第三方来源与致谢

本分支是在上游项目基础上修改的，同时参考了若干第三方资料与资源。这里统一列出来源，便于追溯和合规使用。

| 内容 | 来源 | 许可证 / 说明 |
|---|---|---|
| 原始编辑器源码 | [daidodo/diablo_edit](https://github.com/daidodo/diablo_edit) | MIT License，`LICENSE`，Copyright (c) 2020 DoZerg。本仓库全部修改基于该项目。 |
| `0x69` / 常量版本 105 存档格式 | [prowner/d2s](https://github.com/prowner/d2s)，npm 包 `@d2runewizard/d2s` v2.0.135 | ISC License。其 `105_constant_data.js`、`items.ts` 是逆向 3.2 位流的主要依据；仅作为参考，没有把库代码复制进本仓库。 |
| 5 张基础 Grimoire 图标 | maxroll D2 Planner 资源目录 `https://assets-ng.maxroll.gg/d2planner/images/grimoires/`（`oldbook.webp`, `tome_book.webp`, `codex.webp`, `compendium.webp`, `grimoire.webp`） | 第三方美术资源，**不在本仓库 MIT 许可证覆盖范围内**。已转换为 24-bit BMP 并打包进 `DiabloEdit2.rc` / exe。公开分发前请自行确认授权，或替换为有权使用的图标。 |
| 4 张世界石碎片图标（已下载但尚未接入） | maxroll D2 Planner：`images/shard/mote_of_anguish.webp`、`mote_of_pain.webp`、`mote_of_hatred.webp`、`mote_of_destruction.webp` | 同上，第三方美术资源。 |
| 测试数据与 `.d2i` 交叉验证 | [d2emu](https://d2emu.com) 的 rotw 角色与单件导出 | 仅用于生成测试数据，未复制其代码。 |
| 游戏版本与职业截图 | 用户提供的 `g1.png`~`g6.png` | 仅作文档说明用（游戏画面截图）。 |

## 关于图标资源的提醒

`docs/screenshots/` 中的截图来自游戏实机画面；`Pictcures/盾牌/RotW_*.bmp` 来自 maxroll 图库。这些资源不属于上游 MIT 授权的代码。如果你准备公开发布 Fork，建议：

1. 确认 maxroll 图标的再分发许可；或
2. 用有权使用的图标替换 `RotW_*.bmp`，并相应调整 `Diablo Edit2.cpp` 中的 `PicIndex` 映射；或
3. 在仓库说明中明确这些资源的来源与限制。

本文件即用于满足第 3 点的来源标注要求。
