// Cua so cho kiem thu: an ngay tu luc tao, khong chop len man hinh va khong cuop tieu diem cua nguoi dung.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <SFML/Graphics.hpp>
#ifdef _WIN32
#include <windows.h>

// SFML luon goi ShowWindow(SW_SHOW) khi nhan mot HWND (WindowBase::initialize), nen bo co "hien" va "kich hoat"
// tai day: WM_WINDOWPOSCHANGING den truoc khi cua so doi trang thai.
inline LRESULT CALLBACK hiddenProc(HWND h, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_WINDOWPOSCHANGING) {
        auto* p = reinterpret_cast<WINDOWPOS*>(b);
        p->flags = (p->flags & ~SWP_SHOWWINDOW) | SWP_NOACTIVATE | SWP_NOZORDER;
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
#endif

inline void openHidden(sf::RenderWindow& w, unsigned width, unsigned height) {
#ifdef _WIN32
    SetProcessDPIAware(); // truoc khi tao cua so, nhu SFML: khong thi kich thuoc sai tren man hinh phong to
    WNDCLASSW c = {};
    c.lpfnWndProc = hiddenProc;
    c.hInstance = GetModuleHandleW(nullptr);
    c.lpszClassName = L"TowerHiddenTest";
    RegisterClassW(&c);
    // Khong WS_VISIBLE; nam ngoai man hinh. Song toi het tien trinh: SFML khong huy HWND cua nguoi khac.
    const HWND h = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, c.lpszClassName, L"", WS_POPUP, -32000, -32000,
                                   int(width), int(height), nullptr, nullptr, c.hInstance, nullptr);
    if (h) {
        w.create(h);
    }
    if (!h || IsWindowVisible(h) || GetForegroundWindow() == h || w.getSize() != sf::Vector2u(width, height)) {
        if (h) {
            ShowWindow(h, SW_HIDE);
        }
        fprintf(stderr, "HONG  khong tao duoc cua so an %ux%u\n", width, height);
        std::exit(3);
    }
#else
    w.create(sf::VideoMode(width, height), "test", sf::Style::None);
    w.setVisible(false);
#endif
}

// SFML chi bom thong diep cho cua so no tu tao: bai nao gui phim, chuot qua hang doi thi goi ham nay moi khung.
inline void pumpHidden() {
#ifdef _WIN32
    MSG m;
    while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
#endif
}
