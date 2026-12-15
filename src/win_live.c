#include "win_live.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#define WIN_LIVE_TIMER_ID 1
#define WIN_LIVE_TIMER_MS 33

static WNDPROC g_prev_proc;
static bool g_installed;

static LRESULT CALLBACK win_live_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_ENTERSIZEMOVE) {
        /* Paint from inside the modal loop so the frame callback follows the
         * drag. 33 ms keeps the window responsive without spinning. */
        SetTimer(hwnd, WIN_LIVE_TIMER_ID, WIN_LIVE_TIMER_MS, NULL);
    } else if (msg == WM_EXITSIZEMOVE) {
        KillTimer(hwnd, WIN_LIVE_TIMER_ID);
    } else if (msg == WM_TIMER && wp == WIN_LIVE_TIMER_ID) {
        InvalidateRect(hwnd, NULL, FALSE);
        UpdateWindow(hwnd);
    }
    return CallWindowProcW(g_prev_proc, hwnd, msg, wp, lp);
}

void win_live_attach(void) {
    if (g_installed) return;
    HWND hwnd = (HWND)cui_app_native_window(NULL);
    if (!hwnd) return;
    WNDPROC previous = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)win_live_proc);
    if (!previous) return;
    g_prev_proc = previous;
    g_installed = true;
}

cui_app *win_live_running_app(void) {
    HWND hwnd = (HWND)cui_app_native_window(NULL);
    if (!hwnd) return NULL;
    return (cui_app *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
}

bool win_live_window_minimized(void) {
    HWND hwnd = (HWND)cui_app_native_window(NULL);
    return hwnd ? IsIconic(hwnd) != 0 : false;
}
