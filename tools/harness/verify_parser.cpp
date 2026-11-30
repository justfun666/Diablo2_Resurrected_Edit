// Headless parser / roundtrip verification harness.
// Usage: verify_parser.exe <save.d2s> [more.d2s ...]
// For each save: parse it, dump every item, write <file>.rt, re-read it and
// compare the key fields. This is the quickest way to prove a save is not
// damaged by the editor's bit stream code.
#include "stdafx.h"
#include "Diablo Edit2.h"
#include "D2S_Struct.h"
#include <cstdio>

static void dumpItem(const CD2Item& it, unsigned idx) {
    const CItemMetaData& md = it.MetaData();
    long def = -1, maxdur = -1, curdur = -1;
    int props = -1;
    if (it.pItemInfo.exist()) {
        const CItemInfo& info = *it.pItemInfo;
        if (info.pTpSpInfo.exist()) {
            const CTypeSpecificInfo& ts = *info.pTpSpInfo;
            if (ts.iDefence.exist()) def = ts.iDefence;
            if (ts.iMaxDurability.exist()) maxdur = ts.iMaxDurability;
            if (ts.iCurDur.exist()) curdur = ts.iCurDur;
            props = (int)ts.stPropertyList.mProperty.size();
        }
    }
    CString name = it.ItemName();
    wprintf(L"item %2u code=%.4hs name=[%s] loc=%u pos=%u col=%u row=%u stored=%u simple=%d def=%ld maxdur=%ld curdur=%ld props=%d\n",
            idx, md.sTypeName, (LPCWSTR)name,
            (unsigned)it.iLocation, (unsigned)it.iPosition,
            (unsigned)it.iColumn, (unsigned)it.iRow,
            (unsigned)it.iStoredIn, (int)it.bSimple,
            def, maxdur, curdur, props);
    if (it.pItemInfo.exist() && it.pItemInfo->pExtItemInfo.exist()) {
        const CExtItemInfo& ext = *it.pItemInfo->pExtItemInfo;
        wprintf(L"      quality=%u varGfx=%d class=%d uniID=%d setID=%d guid=0x%x dropLvl=%u gems=%u\n",
                (unsigned)ext.iQuality, (int)ext.bVarGfx, (int)ext.bClass,
                ext.wUniID.exist() ? (int)ext.wUniID : -1,
                ext.wSetID.exist() ? (int)ext.wSetID : -1,
                (unsigned)ext.dwGUID, (unsigned)ext.iDropLevel, (unsigned)ext.nGems);
    }
}

static int verifyOne(const wchar_t* path) {
    CD2S_Struct t;
    try {
        t.ReadFile(path);
    } catch (const CString& msg) {
        std::printf("parse FAILED codepoints:");
        for (int i = 0; i < msg.GetLength(); ++i)
            std::printf(" %04x", (unsigned)msg[i]);
        std::printf("\n");
        return 4;
    } catch (...) {
        std::puts("parse FAILED: unknown exception");
        return 5;
    }
    wprintf(L"OK %s version=0x%x class=%u level=%u items=%u\n", path,
            t.dwVersion, t.charClass, t.charLevel,
            (unsigned)t.ItemList.vItems.size());
    for (size_t i = 0; i < t.ItemList.vItems.size(); ++i)
        dumpItem(t.ItemList.vItems[i], (unsigned)i);

    CString rt(path);
    rt += _T(".rt");
    try {
        t.WriteFile(rt);
    } catch (...) {
        std::puts("write FAILED");
        return 6;
    }
    try {
        CD2S_Struct back;
        back.ReadFile(rt);
        if (back.dwVersion != t.dwVersion || back.charClass != t.charClass ||
            back.charLevel != t.charLevel || back.name() != t.name() ||
            back.ItemList.vItems.size() != t.ItemList.vItems.size()) {
            std::puts("roundtrip MISMATCH");
            return 7;
        }
        wprintf(L"roundtrip OK -> %s\n", (LPCWSTR)rt);
    } catch (...) {
        std::puts("roundtrip re-read FAILED");
        return 8;
    }
    return 0;
}

int wmain(int argc, wchar_t** argv) {
    AfxWinInit(::GetModuleHandle(NULL), NULL, ::GetCommandLine(), 0);
    if (!theApp.TestLoadResources()) {
        std::puts("resource load FAILED");
        return 2;
    }
    if (argc < 2) {
        std::puts("usage: verify_parser.exe <save.d2s> [more.d2s ...]");
        return 1;
    }
    int rc = 0;
    for (int i = 1; i < argc; ++i) {
        const int r = verifyOne(argv[i]);
        if (r && !rc) rc = r;
    }
    return rc;
}
