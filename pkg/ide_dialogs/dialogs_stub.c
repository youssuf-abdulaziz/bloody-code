/* Systems without file dialogs yet. -1 means unsupported; see dialogs.blood. */
#include <stdint.h>

int64_t ide_dialog_open(const uint8_t *dir, uint64_t dir_len, uint8_t *out, uint64_t out_cap) {
    (void)dir; (void)dir_len; (void)out; (void)out_cap;
    return -1;
}

int64_t ide_dialog_folder(const uint8_t *dir, uint64_t dir_len, uint8_t *out, uint64_t out_cap) {
    (void)dir; (void)dir_len; (void)out; (void)out_cap;
    return -1;
}

int64_t ide_dialog_save(const uint8_t *dir, uint64_t dir_len, const uint8_t *name, uint64_t name_len, uint8_t *out, uint64_t out_cap) {
    (void)dir; (void)dir_len; (void)name; (void)name_len; (void)out; (void)out_cap;
    return -1;
}

int64_t ide_dialog_trash(const uint8_t *path, uint64_t path_len) {
    (void)path; (void)path_len;
    return -1;
}

int64_t ide_dialog_reveal(const uint8_t *path, uint64_t path_len) {
    (void)path; (void)path_len;
    return -1;
}

int64_t ide_dialog_light(void) { return -1; }

int64_t ide_dialog_still(void) { return -1; }

int64_t ide_dialog_caret_beat(void) { return -1; }

#ifndef __linux__
int64_t ide_dialog_show_icon(void) { return -1; }
#endif

int64_t ide_dialog_place(uint8_t *out, uint64_t out_cap) {
    (void)out; (void)out_cap;
    return -1;
}

int64_t ide_dialog_put(int64_t left, int64_t top, int64_t right, int64_t bottom, int64_t maximized) {
    (void)left; (void)top; (void)right; (void)bottom; (void)maximized;
    return -1;
}

int64_t ide_dialog_dropped(uint8_t *out, uint64_t out_cap) {
    (void)out; (void)out_cap;
    return -1;
}

int64_t ide_dialog_text_room(int64_t left, int64_t top, int64_t right, int64_t bottom) {
    (void)left; (void)top; (void)right; (void)bottom;
    return -1;
}

int64_t ide_dialog_dropped_text(uint8_t *out, uint64_t out_cap) {
    (void)out; (void)out_cap;
    return -1;
}

/* Replacing a file keeps its mode here, and a hidden file is one whose name begins with a dot. */
int64_t ide_dialog_own_rules(const uint8_t *path, uint64_t path_len) {
    (void)path; (void)path_len;
    return 0;
}

int64_t ide_dialog_make_alike(const uint8_t *from, uint64_t from_len, const uint8_t *to, uint64_t to_len) {
    (void)from; (void)from_len; (void)to; (void)to_len;
    return -1;
}
