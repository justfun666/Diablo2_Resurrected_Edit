// Real dialog probe: instantiate CDlgCharItems, dump grid rects, item draw
// positions and hover tooltip text. Output is written to ./dlgprobe.txt.
// Usage: dlg_probe.exe <save.d2s>
#include "stdafx.h"
#include "Diablo Edit2.h"
#include "D2S_Struct.h"
#include "DlgCharItems.h"
#include <cstdio>

static FILE* g_log = NULL;
#define LOG(...) do { if (g_log) { fwprintf(g_log, __VA_ARGS__); fflush(g_log); } } while (0)

int wmain(int argc, wchar_t** argv) {
    _wfopen_s(&g_log, L"dlgprobe.txt", L"wb");
    LOG(L"=== dlg_probe start ===\n");
    AfxWinInit(::GetModuleHandle(NULL), NULL, ::GetCommandLine(), 0);
    LOG(L"AfxWinInit ok\n");
    if (!theApp.TestLoadResources()) { LOG(L"resources FAILED\n"); return 2; }
    LOG(L"resources ok\n");
    if (argc < 2) { LOG(L"usage: dlg_probe.exe <save.d2s>\n"); return 1; }
    CD2S_Struct s;
    try { s.ReadFile(argv[1]); }
    catch (const CString&) { LOG(L"parse FAILED\n"); return 4; }
    catch (...) { LOG(L"parse FAILED unknown\n"); return 5; }
    LOG(L"parsed class=%u level=%u items=%u\n", s.charClass, s.charLevel,
        (unsigned)s.ItemList.vItems.size());

    CWnd host;
    CString cls = AfxRegisterWndClass(0);
    LOG(L"class=%s\n", (LPCWSTR)cls);
    BOOL ok = host.CreateEx(0, cls, _T("probe"), WS_OVERLAPPEDWINDOW,
                            CRect(0, 0, 1000, 800), NULL, 0);
    LOG(L"host create=%d\n", (int)ok);
    if (!ok) return 6;
    host.ShowWindow(SW_SHOW);

    CDlgCharItems dlg(&host);
    LOG(L"dlg constructed\n");
    if (!dlg.Create(CDlgCharItems::IDD, &host)) {
        LOG(L"dialog Create FAILED\n"); return 7;
    }
    LOG(L"dialog created\n");
    CRect rc;
    dlg.GetClientRect(&rc);
    LOG(L"dialog client = %d x %d\n", rc.Width(), rc.Height());

    dlg.UpdateUI(s);
    LOG(L"UpdateUI done\n");
    dlg.ProbeDump();
    int probes[] = { 6, 7, 12, 17, 24, 25, 26, 5 };
    for (int pi : probes) {
        LOG(L"--- hover item %d ---\n", pi);
        dlg.ProbeHover(pi);
    }

    dlg.DestroyWindow();
    host.DestroyWindow();
    LOG(L"=== done ===\n");
    if (g_log) fclose(g_log);
    return 0;
}
