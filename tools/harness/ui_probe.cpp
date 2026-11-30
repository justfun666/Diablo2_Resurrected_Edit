// UI-layer probe: check every item's display name and bitmap resource.
// Usage: ui_probe.exe <save.d2s>
#include "stdafx.h"
#include "Diablo Edit2.h"
#include "D2S_Struct.h"
#include <cstdio>

static int g_badPic = 0, g_badName = 0, g_totalItems = 0;

static void probeItem(const CD2Item& it, unsigned idx) {
    const CItemMetaData& md = it.MetaData();
    ++g_totalItems;
    int pic = IDB_BITMAP0 + md.PicIndex;
    CBitmap bmp;
    BOOL bmpOk = FALSE;
    try { bmpOk = bmp.LoadBitmap(pic); } catch (...) { bmpOk = FALSE; }
    if (!bmpOk) ++g_badPic;
    else bmp.DeleteObject();
    CString nm = it.ItemName();
    if (nm.IsEmpty()) ++g_badName;
    wprintf(L"#%02u %.4hs name=[%s] loc=%u pos=%u col=%u row=%u store=%u simple=%u pic=%d(%s)\n",
        idx, md.sTypeName, (LPCWSTR)nm,
        (unsigned)it.iLocation, (unsigned)it.iPosition, (unsigned)it.iColumn,
        (unsigned)it.iRow, (unsigned)it.iStoredIn, (unsigned)it.bSimple,
        pic, bmpOk ? L"OK" : L"MISSING");
}

int wmain(int argc, wchar_t** argv) {
    AfxWinInit(::GetModuleHandle(NULL), NULL, ::GetCommandLine(), 0);
    if (!theApp.TestLoadResources()) { std::puts("resources FAILED"); return 2; }
    if (argc < 2) { std::puts("usage: ui_probe.exe <save.d2s>"); return 1; }
    CD2S_Struct s;
    try { s.ReadFile(argv[1]); }
    catch (const CString& msg) {
        std::printf("parse FAILED:");
        for (int i = 0; i < msg.GetLength(); ++i) std::printf(" %04x", (unsigned)msg[i]);
        std::printf("\n"); return 4;
    } catch (...) { std::puts("parse FAILED unknown"); return 5; }

    wprintf(L"parsed: class=%u level=%u items=%u\n", s.charClass, s.charLevel,
        (unsigned)s.ItemList.vItems.size());
    for (size_t i = 0; i < s.ItemList.vItems.size(); ++i)
        probeItem(s.ItemList.vItems[i], (unsigned)i);
    wprintf(L"\nSUMMARY items=%d missingPic=%d emptyName=%d\n", g_totalItems, g_badPic, g_badName);
    return 0;
}
