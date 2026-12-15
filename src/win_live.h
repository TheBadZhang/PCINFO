#ifndef PCINFO_WIN_LIVE_H
#define PCINFO_WIN_LIVE_H

#include <stdbool.h>

#include <cui/cui_app.h>

/* Keeps the content live while Windows runs its own modal loop for a window
 * move or resize. A move sends no WM_PAINT/WM_SIZE at all, and the app loop
 * is parked inside that modal loop, so the window would otherwise keep the
 * picture from the moment the drag started.
 *
 * Attaching subclasses the CUI window: WM_ENTERSIZEMOVE starts a 33 ms timer
 * that invalidates the window, and those paints make CUI run its frame
 * callback (installed by cui_app_run) from inside the modal loop. Resizing
 * already sends WM_SIZE, which CUI treats the same way once the callback
 * exists. */
void win_live_attach(void);

/* The window stores the running cui_app in GWLP_USERDATA (cui_app_run() owns
 * it, so a callback cannot name it directly). */
cui_app *win_live_running_app(void);

/* True while the window is minimized: the event loop then skips its timed
 * wakeups instead of collecting data nobody can see. */
bool win_live_window_minimized(void);

#endif
