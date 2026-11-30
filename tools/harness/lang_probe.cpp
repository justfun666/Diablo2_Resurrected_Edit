// Dump language section bounds and probe indices used by the RotW patch.
// Output is written to ./langsect.txt.
#include "stdafx.h"
#include "Diablo Edit2.h"
#include <cstdio>

int wmain() {
    AfxWinInit(::GetModuleHandle(NULL), NULL, ::GetCommandLine(), 0);
    if (!theApp.TestLoadResources()) { std::puts("FAILED"); return 2; }
    FILE* f = NULL;
    _wfopen_s(&f, L"langsect.txt", L"wb");
    if (!f) return 3;
    fwprintf(f, L"SetItemNameSize=%u\n", theApp.SetItemNameSize());
    fwprintf(f, L"UniqueNameSize=%u\n", theApp.UniqueNameSize());
    fwprintf(f, L"ClassSkillTabName(0,7)=[%s]\n", (LPCWSTR)theApp.ClassSkillTabName(0, 7));
    fwprintf(f, L"ClassName(7)=[%s]\n", (LPCWSTR)theApp.ClassName(7));
    fwprintf(f, L"SetItemName(127)=[%s]\n", (LPCWSTR)theApp.SetItemName(127));
    fwprintf(f, L"SetItemName(135)=[%s]\n", (LPCWSTR)theApp.SetItemName(135));
    fwprintf(f, L"SetItemName(136)=[%s]\n", (LPCWSTR)theApp.SetItemName(136));
    fwprintf(f, L"SetItemName(139)=[%s]\n", (LPCWSTR)theApp.SetItemName(139));
    fwprintf(f, L"SetItemName(200)=[%s]\n", (LPCWSTR)theApp.SetItemName(200));
    fwprintf(f, L"UniqueName(373)=[%s]\n", (LPCWSTR)theApp.UniqueName(373));
    fwprintf(f, L"PropertyName(188)=[%s]\n", (LPCWSTR)theApp.PropertyName(188));
    fclose(f);
    return 0;
}
