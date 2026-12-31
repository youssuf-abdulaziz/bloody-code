/* The icon of the window under X11, for window managers and panels that find no entry in the menu for the app, as with
 * the portable version. Blood's window library sets none. Under Wayland the icon comes from the entry in the menu. */
#include <stdint.h>

#if __has_include(<xcb/xcb.h>)
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <xcb/xcb.h>
#include "icon_pixels.h"

/* The app is linked with this library by its window. Anything else that uses this package goes without. */
#pragma weak xcb_connect
#pragma weak xcb_connection_has_error
#pragma weak xcb_disconnect
#pragma weak xcb_get_setup
#pragma weak xcb_setup_roots_iterator
#pragma weak xcb_screen_next
#pragma weak xcb_intern_atom
#pragma weak xcb_intern_atom_reply
#pragma weak xcb_query_tree
#pragma weak xcb_query_tree_reply
#pragma weak xcb_query_tree_children
#pragma weak xcb_query_tree_children_length
#pragma weak xcb_get_property
#pragma weak xcb_get_property_reply
#pragma weak xcb_get_property_value
#pragma weak xcb_get_property_value_length
#pragma weak xcb_change_property_checked
#pragma weak xcb_request_check

static xcb_atom_t atom(xcb_connection_t *x, const char *name) {
    xcb_intern_atom_reply_t *r = xcb_intern_atom_reply(x, xcb_intern_atom(x, 0, (uint16_t)strlen(name), name), NULL);
    xcb_atom_t a = r ? r->atom : XCB_ATOM_NONE;
    free(r);
    return a;
}

/* Gives the icon to every window of this process below `parent`, and says to how many. A window manager puts a frame
 * or two around a window, so it can be some levels down. Everything of one level is asked at once. */
static int64_t give(xcb_connection_t *x, xcb_window_t parent, xcb_atom_t pid, xcb_atom_t icon, int levels) {
    xcb_query_tree_reply_t *tree = xcb_query_tree_reply(x, xcb_query_tree(x, parent), NULL);
    if (!tree) return 0;
    int64_t given = 0;
    int n = xcb_query_tree_children_length(tree);
    const xcb_window_t *child = xcb_query_tree_children(tree);
    xcb_get_property_cookie_t *asked = n > 0 ? calloc((size_t)n, sizeof *asked) : NULL;
    if (asked) {
        for (int i = 0; i < n; i++) asked[i] = xcb_get_property(x, 0, child[i], pid, XCB_ATOM_CARDINAL, 0, 1);
        for (int i = 0; i < n; i++) {
            xcb_get_property_reply_t *r = xcb_get_property_reply(x, asked[i], NULL);
            uint32_t owner = 0;
            if (r && r->format == 32 && xcb_get_property_value_length(r) == 4) memcpy(&owner, xcb_get_property_value(r), 4);
            free(r);
            if (owner == (uint32_t)getpid()) {
                xcb_void_cookie_t sent = xcb_change_property_checked(x, XCB_PROP_MODE_REPLACE, child[i], icon, XCB_ATOM_CARDINAL, 32,
                                                                     sizeof icon_pixels / sizeof icon_pixels[0], icon_pixels);
                xcb_generic_error_t *wrong = xcb_request_check(x, sent);
                if (!wrong) given++;
                free(wrong);
            }
        }
        free(asked);
        for (int i = 0; i < n && !given && levels > 1; i++) given += give(x, child[i], pid, icon, levels - 1);
    }
    free(tree);
    return given;
}

int64_t ide_dialog_show_icon(void) {
    const char *wayland = getenv("WAYLAND_DISPLAY");
    /* Asking there would start a whole X server for nothing. */
    if ((wayland && *wayland) || !xcb_connect) return -1;
    xcb_connection_t *x = xcb_connect(NULL, NULL);
    int64_t given = 0;
    if (!xcb_connection_has_error(x)) {
        xcb_atom_t pid = atom(x, "_NET_WM_PID"), icon = atom(x, "_NET_WM_ICON");
        if (pid && icon) {
            for (xcb_screen_iterator_t s = xcb_setup_roots_iterator(xcb_get_setup(x)); s.rem && !given; xcb_screen_next(&s)) given = give(x, s.data->root, pid, icon, 3);
        }
    }
    xcb_disconnect(x);
    return given;
}
#else
int64_t ide_dialog_show_icon(void) { return -1; }
#endif
