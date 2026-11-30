// 新物品往返验证 harness
// 用法: newitems_probe.exe <源存档> <输出存档>
// 作用: 用编辑器自身的元数据/位流代码, 把 33 件 RotW 新物品各造一件塞进存档并写盘,
//       随后由 d2s 权威库回读, 验证"编辑器写入的位流能被他方正确解析"(即不会写坏存档)。
#include "stdafx.h"
#include "Diablo Edit2.h"
#include "D2S_Struct.h"
#include <cstdio>
#include <cstring>

// 与 Diablo Edit2.cpp 中 ReadItemRes() 的注入表保持一致的物品码清单
static const char* kNewCodes[] = {
    "wa1", "wa2", "wa3", "wa4", "wa5", "wa6", "wa7", "wa8", "wa9", "waa",
    "wab", "wac", "wad", "wae", "waf",
    "xa1", "xa2", "xa3", "xa4", "xa5",
    "ua1", "ua2", "ua3", "ua4", "ua5",
    "um1", "um2", "um3", "um4", "um5", "um6",
    "cs2", "cjw",
};

static DWORD MakeId(const char* code) {
    char c4[4] = { ' ', ' ', ' ', ' ' };
    const size_t n = ::strlen(code);
    ::memcpy(c4, code, n < 4 ? n : 3);
    DWORD id;
    ::memcpy(&id, c4, 4);
    return id;
}

int wmain(int argc, wchar_t** argv) {
    AfxWinInit(::GetModuleHandle(NULL), NULL, ::GetCommandLine(), 0);
    if (!theApp.TestLoadResources()) {
        std::puts("resource load FAILED");
        return 2;
    }
    if (argc < 3) {
        std::puts("usage: newitems_probe <in.d2s> <out.d2s>");
        return 1;
    }

    CD2S_Struct s;
    try {
        s.ReadFile(argv[1]);
    } catch (...) {
        std::puts("read FAILED");
        return 3;
    }
    const size_t before = s.ItemList.vItems.size();
    wprintf(L"read OK items=%u\n", (unsigned)before);

    // 逐件造物品: 放进储物箱(grid)的空位
    int made = 0, unknown = 0;
    int col = 0, row = 0;
    for (const char* code : kNewCodes) {
        const DWORD id = MakeId(code);
        const CItemMetaData* meta = theApp.ItemMetaData(id);
        if (!meta) {
            wprintf(L"MISSING meta %.4hs\n", code);
            ++unknown;
            continue;
        }
        CD2Item item(id);
        item.dwVersion = s.dwVersion;
        item.bIdentified = TRUE;
        item.iLocation = 0;         // 0 = grid(储物箱)
        item.iPosition = 0;
        item.iColumn = (BYTE)col;
        item.iRow = (BYTE)row;
        item.iStoredIn = 1;         // 1 = inventory(grid 页)
        // 占格推进, 避免重叠: 每件占 2 列, 换行处理
        col += 2;
        if (col >= 10) {
            col = 0;
            row += 2;
        }
        if (!item.bSimple && item.pItemInfo.exist()) {
            auto& info = *item.pItemInfo;
            if (info.pExtItemInfo.exist()) {
                auto& ext = *info.pExtItemInfo;
                ext.iQuality = 2;               // normal, 无需前后缀, 位流最简单
                ext.iDropLevel = 1;
                ext.bVarGfx = 0;
                ext.bClass = 0;
            }
            if (info.pTpSpInfo.exist()) {
                auto& ts = *info.pTpSpInfo;
                if (ts.iDefence.exist()) ts.iDefence = 5 + 10;      // 显示值 5
                if (ts.iMaxDurability.exist()) ts.iMaxDurability = 20;
                if (ts.iCurDur.exist()) ts.iCurDur = 20;
                if (ts.iQuantity.exist()) ts.iQuantity = 1;
            }
        }
        s.ItemList.vItems.push_back(item);
        ++made;
        wprintf(L"  add %.4hs  name=[%s]\n", code, (LPCWSTR)item.ItemName());
    }
    wprintf(L"made=%d unknown=%d total=%u\n", made, unknown,
            (unsigned)s.ItemList.vItems.size());

    try {
        s.WriteFile(argv[2]);
    } catch (...) {
        std::puts("write FAILED");
        return 4;
    }
    wprintf(L"wrote %s\n", argv[2]);

    // 自读回验: 编辑器自己能不能读回自己写的档
    CD2S_Struct back;
    try {
        back.ReadFile(argv[2]);
        wprintf(L"self re-read OK items=%u\n", (unsigned)back.ItemList.vItems.size());
    } catch (const CString& msg) {
        std::printf("self re-read FAILED codepoints:");
        for (int i = 0; i < msg.GetLength(); ++i)
            std::printf(" %04x", (unsigned)msg[i]);
        std::printf("\n");
        return 5;
    }
    return 0;
}
