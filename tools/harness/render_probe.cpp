// Offscreen render probe: paint the items dialog into a DIB and count pixels.
// Output bitmap is written to ./items_render.bmp.
// Usage: render_probe.exe <save.d2s>
#include "stdafx.h"
#include "Diablo Edit2.h"
#include "D2S_Struct.h"
#include <cstdio>

int wmain(int argc, wchar_t** argv) {
    AfxWinInit(::GetModuleHandle(NULL), NULL, ::GetCommandLine(), 0);
    if (!theApp.TestLoadResources()) { std::puts("resources FAILED"); return 2; }
    if (argc < 2) { std::puts("usage: render_probe.exe <save.d2s>"); return 1; }
    CD2S_Struct s;
    try { s.ReadFile(argv[1]); }
    catch (const CString&) { std::puts("parse FAILED"); return 4; }
    catch (...) { std::puts("parse FAILED unknown"); return 5; }
    wprintf(L"parsed class=%u items=%u\n", s.charClass, (unsigned)s.ItemList.vItems.size());

    CWnd wndHost;
    wndHost.CreateEx(0, AfxRegisterWndClass(0), _T("probe"), WS_OVERLAPPEDWINDOW,
                   CRect(0, 0, 1000, 800), NULL, 0);
    wndHost.ShowWindow(SW_SHOW);

    CDialog dlg;
    if (!dlg.Create(IDD_DIALOG_CharItems, &wndHost)) {
        std::puts("Create FAILED"); return 6;
    }
    CRect dr;
    dlg.GetClientRect(&dr);
    wprintf(L"dialog client = %d x %d\n", dr.Width(), dr.Height());

    CDC* pDC = dlg.GetDC();
    CDC memDC;
    memDC.CreateCompatibleDC(pDC);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(pDC, dr.Width(), dr.Height());
    CBitmap* pOld = memDC.SelectObject(&bmp);
    memDC.FillSolidRect(&dr, RGB(255, 255, 255));
    dlg.SendMessage(WM_PRINT, (WPARAM)memDC.GetSafeHdc(),
                    PRF_CLIENT | PRF_CHILDREN | PRF_ERASEBKGND);
    memDC.SelectObject(pOld);

    BITMAP bi;
    bmp.GetBitmap(&bi);
    std::vector<DWORD> px((size_t)bi.bmWidth * bi.bmHeight, 0);
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = bi.bmWidth;
    bmi.bmiHeader.biHeight = -bi.bmHeight;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    int lines = GetDIBits(memDC.GetSafeHdc(), (HBITMAP)bmp.GetSafeHandle(), 0,
                          bi.bmHeight, px.data(), &bmi, DIB_RGB_COLORS);
    wprintf(L"bitmap %d x %d, GetDIBits lines=%d\n", bi.bmWidth, bi.bmHeight, lines);

    size_t total = px.size(), colored = 0, white = 0, gray = 0;
    for (auto v : px) {
        int r = v & 0xFF, g = (v >> 8) & 0xFF, b = (v >> 16) & 0xFF;
        if (r == 255 && g == 255 && b == 255) ++white;
        else if (abs(r - g) < 12 && abs(g - b) < 12) ++gray;
        else ++colored;
    }
    wprintf(L"pixels total=%zu white=%zu gray=%zu COLORED=%zu\n", total, white, gray, colored);

    BITMAPFILEHEADER fh = {};
    BITMAPINFOHEADER ih = bmi.bmiHeader;
    ih.biHeight = bi.bmHeight;
    ih.biSizeImage = (DWORD)(px.size() * 4);
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(fh) + sizeof(ih);
    fh.bfSize = fh.bfOffBits + ih.biSizeImage;
    FILE* f = NULL;
    if (0 == _wfopen_s(&f, L"items_render.bmp", L"wb") && f) {
        fwrite(&fh, sizeof(fh), 1, f);
        fwrite(&ih, sizeof(ih), 1, f);
        fwrite(px.data(), 4, px.size(), f);
        fclose(f);
        wprintf(L"saved items_render.bmp\n");
    }
    dlg.ReleaseDC(pDC);
    dlg.DestroyWindow();
    wndHost.DestroyWindow();
    return 0;
}
