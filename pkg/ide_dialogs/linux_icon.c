/* The icon of the window under X11, for window managers and panels that find no entry in the menu for the app, as with
 * the portable version. Blood's window library sets none. Under Wayland the icon comes from the entry in the menu. */
#define _GNU_SOURCE
#include <stdint.h>

#if __has_include(<xcb/xcb.h>)
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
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

/* Whether a window that has the number of this process is really its own: a program on another computer or in a
 * container can have the same number. The window library names the class after the file of the program. */
static int is_own(xcb_connection_t *x, xcb_window_t window) {
    char path[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", path, sizeof path - 1);
    if (n <= 0) return 0;
    path[n] = 0;
    const char *name = strrchr(path, '/');
    name = name ? name + 1 : path;
    size_t len = strlen(name) + 1;
    xcb_get_property_reply_t *r = xcb_get_property_reply(x, xcb_get_property(x, 0, window, XCB_ATOM_WM_CLASS, XCB_ATOM_STRING, 0, 128), NULL);
    int same = r && r->format == 8 && (size_t)xcb_get_property_value_length(r) >= len && !memcmp(xcb_get_property_value(r), name, len);
    free(r);
    return same;
}

/* Whether the window went to Wayland: the variable alone can be left from a session that is gone, and then the
 * window library takes X11. */
static int has_wayland(void) {
    const char *name = getenv("WAYLAND_DISPLAY"), *folder = getenv("XDG_RUNTIME_DIR");
    if (!name || !*name) return 0;
    struct sockaddr_un to = { .sun_family = AF_UNIX };
    int n = *name == '/' ? snprintf(to.sun_path, sizeof to.sun_path, "%s", name)
                         : snprintf(to.sun_path, sizeof to.sun_path, "%s/%s", folder ? folder : "", name);
    if (n <= 0 || (size_t)n >= sizeof to.sun_path) return 0;
    int s = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (s < 0) return 0;
    int there = connect(s, (struct sockaddr *)&to, sizeof to) == 0;
    close(s);
    return there;
}

/* Gives the icon to the window of this process below `root`, and says to how many. A window manager puts a frame or two
 * around a window, so it can be some levels down. A whole level is asked at once, because every answer that is waited
 * for takes long when the screen is on another computer. */
static int64_t give(xcb_connection_t *x, xcb_window_t root, xcb_atom_t pid, xcb_atom_t icon) {
    int64_t given = 0;
    size_t n = 1;
    xcb_window_t *level = malloc(sizeof *level);
    if (level) *level = root;
    for (int depth = 0; depth < 3 && level && n && !given; depth++) {
        xcb_query_tree_cookie_t *trees = calloc(n, sizeof *trees);
        xcb_window_t *next = NULL;
        size_t found = 0;
        for (size_t i = 0; trees && i < n; i++) trees[i] = xcb_query_tree(x, level[i]);
        for (size_t i = 0; trees && i < n; i++) {
            xcb_query_tree_reply_t *tree = xcb_query_tree_reply(x, trees[i], NULL);
            size_t more = tree ? (size_t)xcb_query_tree_children_length(tree) : 0;
            xcb_window_t *grown = more ? realloc(next, (found + more) * sizeof *next) : NULL;
            if (grown) {
                next = grown;
                memcpy(next + found, xcb_query_tree_children(tree), more * sizeof *next);
                found += more;
            }
            free(tree);
        }
        free(trees);
        free(level);
        level = next;
        n = found;
        xcb_get_property_cookie_t *asked = n ? calloc(n, sizeof *asked) : NULL;
        for (size_t i = 0; asked && i < n; i++) asked[i] = xcb_get_property(x, 0, level[i], pid, XCB_ATOM_CARDINAL, 0, 1);
        for (size_t i = 0; asked && i < n; i++) {
            xcb_get_property_reply_t *r = xcb_get_property_reply(x, asked[i], NULL);
            uint32_t owner = 0;
            if (r && r->format == 32 && xcb_get_property_value_length(r) == 4) memcpy(&owner, xcb_get_property_value(r), 4);
            free(r);
            if (owner != (uint32_t)getpid() || !is_own(x, level[i])) continue;
            xcb_void_cookie_t sent = xcb_change_property_checked(x, XCB_PROP_MODE_REPLACE, level[i], icon, XCB_ATOM_CARDINAL, 32,
                                                                 sizeof icon_pixels / sizeof icon_pixels[0], icon_pixels);
            xcb_generic_error_t *wrong = xcb_request_check(x, sent);
            if (!wrong) given++;
            free(wrong);
        }
        free(asked);
    }
    free(level);
    return given;
}

int64_t ide_dialog_show_icon(void) {
    /* Asking there would start a whole X server for nothing. */
    if (!xcb_connect || has_wayland()) return -1;
    xcb_connection_t *x = xcb_connect(NULL, NULL);
    int64_t given = 0;
    if (!xcb_connection_has_error(x)) {
        xcb_atom_t pid = atom(x, "_NET_WM_PID"), icon = atom(x, "_NET_WM_ICON");
        if (pid && icon) {
            for (xcb_screen_iterator_t s = xcb_setup_roots_iterator(xcb_get_setup(x)); s.rem && !given; xcb_screen_next(&s)) given = give(x, s.data->root, pid, icon);
        }
    }
    xcb_disconnect(x);
    return given;
}
#else
int64_t ide_dialog_show_icon(void) { return -1; }
#endif
