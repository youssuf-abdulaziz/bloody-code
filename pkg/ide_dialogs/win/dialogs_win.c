/* The Windows file dialogs, Recycle Bin and File Explorer. The dialogs return the number of UTF-8 bytes
 * written to `out`: each path followed by a NUL, or 0 when cancelled. The others return 0 when done.
 * -2 means failed and -3 that the Recycle Bin cannot take it; see dialogs.blood. */
#define COBJMACROS
#include <windows.h>
#include <commdlg.h>
#include <initguid.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define FAILED_CODE (-2)
#define NO_TRASH_CODE (-3)
#define RULES_CODE (-4)
/* Below it stands an error number as `errno` has them. */
#define ERRNO_CODE (-100)
/* Room for many long paths chosen at once. */
#define FILE_CHARS 65536u

static wchar_t *to_wide(const uint8_t *text, uint64_t len) {
    if (len > 65536u) return NULL;
    int n = len == 0 ? 0 : MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)text, (int)len, NULL, 0);
    if (len != 0 && n <= 0) return NULL;
    wchar_t *w = calloc((size_t)n + 1u, sizeof *w);
    if (w != NULL && n > 0) MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)text, (int)len, w, n);
    return w;
}

static wchar_t *full_path(const wchar_t *path) {
    DWORD n = GetFullPathNameW(path, 0, NULL, NULL);
    if (n == 0) return NULL;
    wchar_t *full = calloc((size_t)n, sizeof *full);
    if (full != NULL && GetFullPathNameW(path, n, full, NULL) >= n) { free(full); return NULL; }
    return full;
}

/* `full_path` of an absolute path, unless that would be another file: Windows drops dots and spaces at the
 * end of a name, which other systems can create. */
static wchar_t *same_path(const wchar_t *path) {
    wchar_t *full = path != NULL && path[0] != 0 ? full_path(path) : NULL;
    if (full != NULL && wcslen(full) != wcslen(path)) { free(full); return NULL; }
    return full;
}

/* Appends "folder\name", or `name` alone when there is no folder. Returns false when it does not fit. */
static BOOL put_path(uint8_t *out, uint64_t cap, uint64_t *used, const wchar_t *folder, const wchar_t *name) {
    size_t f = folder == NULL ? 0 : wcslen(folder);
    size_t n = wcslen(name);
    wchar_t *path = calloc(f + n + 2u, sizeof *path);
    if (path == NULL) return FALSE;
    if (f > 0) {
        memcpy(path, folder, f * sizeof *path);
        if (path[f - 1u] != L'\\') path[f++] = L'\\';
    }
    memcpy(path + f, name, n * sizeof *path);
    uint64_t room = cap - *used;
    int wrote = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, path, -1, (char *)out + *used, room > 0x7fffffff ? 0x7fffffff : (int)room, NULL, NULL);
    free(path);
    if (room == 0 || wrote <= 0) return FALSE;
    *used += (uint64_t)wrote;
    return TRUE;
}

static int64_t run(BOOL save, const uint8_t *dir, uint64_t dir_len, const uint8_t *name, uint64_t name_len, uint8_t *out, uint64_t cap) {
    int64_t result = FAILED_CODE;
    wchar_t *wdir = to_wide(dir, dir_len);
    wchar_t *wname = to_wide(name, name_len);
    wchar_t *start = wdir != NULL && wdir[0] != 0 ? full_path(wdir) : NULL;
    wchar_t *file = calloc(FILE_CHARS, sizeof *file);
    /* The open dialog moves the working directory, which relative paths of open files depend on. */
    DWORD cwd_len = GetCurrentDirectoryW(0, NULL);
    wchar_t *cwd = calloc((size_t)cwd_len + 1u, sizeof *cwd);
    if (wdir == NULL || wname == NULL || file == NULL || cwd == NULL || wcslen(wname) >= FILE_CHARS) goto done;
    if (cwd_len > 0) GetCurrentDirectoryW(cwd_len, cwd);
    memcpy(file, wname, wcslen(wname) * sizeof *file);

    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    OPENFILENAMEW o = {0};
    o.lStructSize = sizeof o;
    o.hwndOwner = GetActiveWindow();
    o.lpstrFilter = L"All files\0*.*\0";
    o.lpstrFile = file;
    o.nMaxFile = FILE_CHARS;
    o.lpstrInitialDir = start;
    o.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_HIDEREADONLY
        | (save ? OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST : OFN_ALLOWMULTISELECT | OFN_FILEMUSTEXIST);
    BOOL ok = save ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o);
    DWORD why = ok ? 0 : CommDlgExtendedError();
    if (SUCCEEDED(com)) CoUninitialize();
    if (cwd[0] != 0) SetCurrentDirectoryW(cwd);
    if (!ok) { result = why == 0 ? 0 : FAILED_CODE; goto done; }

    uint64_t used = 0;
    const wchar_t *next = file + wcslen(file) + 1;
    BOOL fits = TRUE;
    if (save || *next == 0) {
        fits = put_path(out, cap, &used, NULL, file);
    } else {
        /* Several files: the folder first, then each name. */
        for (; fits && *next != 0; next += wcslen(next) + 1) fits = put_path(out, cap, &used, file, next);
    }
    if (fits) result = (int64_t)used;
done:
    free(cwd);
    free(file);
    free(start);
    free(wname);
    free(wdir);
    return result;
}

int64_t ide_dialog_open(const uint8_t *dir, uint64_t dir_len, uint8_t *out, uint64_t out_cap) {
    return run(FALSE, dir, dir_len, NULL, 0, out, out_cap);
}

int64_t ide_dialog_folder(const uint8_t *dir, uint64_t dir_len, uint8_t *out, uint64_t out_cap) {
    int64_t result = FAILED_CODE;
    IFileOpenDialog *dialog = NULL;
    IShellItem *item = NULL;
    wchar_t *path = NULL;
    wchar_t *wdir = to_wide(dir, dir_len);
    wchar_t *start = wdir != NULL && wdir[0] != 0 ? full_path(wdir) : NULL;
    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileOpenDialog, (void **)&dialog))) goto done;
    DWORD options = 0;
    if (FAILED(IFileOpenDialog_GetOptions(dialog, &options))) goto done;
    if (FAILED(IFileOpenDialog_SetOptions(dialog, options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_NOCHANGEDIR))) goto done;
    if (start != NULL && SUCCEEDED(SHCreateItemFromParsingName(start, NULL, &IID_IShellItem, (void **)&item))) {
        IFileOpenDialog_SetFolder(dialog, item);
        IShellItem_Release(item);
        item = NULL;
    }
    HRESULT shown = IFileOpenDialog_Show(dialog, GetActiveWindow());
    if (shown == HRESULT_FROM_WIN32(ERROR_CANCELLED)) { result = 0; goto done; }
    if (FAILED(shown) || FAILED(IFileOpenDialog_GetResult(dialog, &item))) goto done;
    if (FAILED(IShellItem_GetDisplayName(item, SIGDN_FILESYSPATH, &path))) goto done;
    uint64_t used = 0;
    if (put_path(out, out_cap, &used, NULL, path)) result = (int64_t)used;
done:
    if (path != NULL) CoTaskMemFree(path);
    if (item != NULL) IShellItem_Release(item);
    if (dialog != NULL) IFileOpenDialog_Release(dialog);
    if (SUCCEEDED(com)) CoUninitialize();
    free(start);
    free(wdir);
    return result;
}

int64_t ide_dialog_save(const uint8_t *dir, uint64_t dir_len, const uint8_t *name, uint64_t name_len, uint8_t *out, uint64_t out_cap) {
    return run(TRUE, dir, dir_len, name, name_len, out, out_cap);
}

/* Watches a deletion, because Windows deletes for good what the Recycle Bin cannot take. */
typedef struct {
    IFileOperationProgressSink base;
    BOOL refused;
} RecycleOnly;

static HRESULT STDMETHODCALLTYPE sink_query(IFileOperationProgressSink *self, REFIID id, void **out) {
    if (IsEqualIID(id, &IID_IUnknown) || IsEqualIID(id, &IID_IFileOperationProgressSink)) { *out = self; return S_OK; }
    *out = NULL;
    return E_NOINTERFACE;
}
/* It lives on the stack of the call that uses it. */
static ULONG STDMETHODCALLTYPE sink_ref(IFileOperationProgressSink *self) { (void)self; return 1; }
static HRESULT STDMETHODCALLTYPE sink_none(IFileOperationProgressSink *self) { (void)self; return S_OK; }
static HRESULT STDMETHODCALLTYPE sink_finish(IFileOperationProgressSink *self, HRESULT r) { (void)self; (void)r; return S_OK; }
static HRESULT STDMETHODCALLTYPE sink_pre_rename(IFileOperationProgressSink *self, DWORD f, IShellItem *i, LPCWSTR n) { (void)self; (void)f; (void)i; (void)n; return S_OK; }
static HRESULT STDMETHODCALLTYPE sink_post_rename(IFileOperationProgressSink *self, DWORD f, IShellItem *i, LPCWSTR n, HRESULT r, IShellItem *c) { (void)self; (void)f; (void)i; (void)n; (void)r; (void)c; return S_OK; }
static HRESULT STDMETHODCALLTYPE sink_pre_move(IFileOperationProgressSink *self, DWORD f, IShellItem *i, IShellItem *d, LPCWSTR n) { (void)self; (void)f; (void)i; (void)d; (void)n; return S_OK; }
static HRESULT STDMETHODCALLTYPE sink_post_move(IFileOperationProgressSink *self, DWORD f, IShellItem *i, IShellItem *d, LPCWSTR n, HRESULT r, IShellItem *c) { (void)self; (void)f; (void)i; (void)d; (void)n; (void)r; (void)c; return S_OK; }
static HRESULT STDMETHODCALLTYPE sink_pre_delete(IFileOperationProgressSink *self, DWORD flags, IShellItem *item) {
    (void)item;
    if ((flags & TSF_DELETE_RECYCLE_IF_POSSIBLE) != 0) return S_OK;
    ((RecycleOnly *)self)->refused = TRUE;
    return E_ABORT;
}
static HRESULT STDMETHODCALLTYPE sink_post_delete(IFileOperationProgressSink *self, DWORD f, IShellItem *i, HRESULT r, IShellItem *c) { (void)self; (void)f; (void)i; (void)r; (void)c; return S_OK; }
static HRESULT STDMETHODCALLTYPE sink_pre_new(IFileOperationProgressSink *self, DWORD f, IShellItem *d, LPCWSTR n) { (void)self; (void)f; (void)d; (void)n; return S_OK; }
static HRESULT STDMETHODCALLTYPE sink_post_new(IFileOperationProgressSink *self, DWORD f, IShellItem *d, LPCWSTR n, LPCWSTR t, DWORD a, HRESULT r, IShellItem *c) { (void)self; (void)f; (void)d; (void)n; (void)t; (void)a; (void)r; (void)c; return S_OK; }
static HRESULT STDMETHODCALLTYPE sink_progress(IFileOperationProgressSink *self, UINT total, UINT done) { (void)self; (void)total; (void)done; return S_OK; }

static IFileOperationProgressSinkVtbl recycle_only = {
    .QueryInterface = sink_query, .AddRef = sink_ref, .Release = sink_ref,
    .StartOperations = sink_none, .FinishOperations = sink_finish,
    .PreRenameItem = sink_pre_rename, .PostRenameItem = sink_post_rename,
    .PreMoveItem = sink_pre_move, .PostMoveItem = sink_post_move,
    .PreCopyItem = sink_pre_move, .PostCopyItem = sink_post_move,
    .PreDeleteItem = sink_pre_delete, .PostDeleteItem = sink_post_delete,
    .PreNewItem = sink_pre_new, .PostNewItem = sink_post_new,
    .UpdateProgress = sink_progress, .ResetTimer = sink_none, .PauseTimer = sink_none, .ResumeTimer = sink_none,
};

int64_t ide_dialog_trash(const uint8_t *path, uint64_t path_len) {
    int64_t result = FAILED_CODE;
    IFileOperation *op = NULL;
    IShellItem *item = NULL;
    RecycleOnly sink = { { &recycle_only }, FALSE };
    wchar_t *wide = to_wide(path, path_len);
    wchar_t *full = same_path(wide);
    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (full == NULL) goto done;
    if (FAILED(CoCreateInstance(&CLSID_FileOperation, NULL, CLSCTX_INPROC_SERVER, &IID_IFileOperation, (void **)&op))) goto done;
    HWND owner = GetActiveWindow();
    if (owner != NULL) IFileOperation_SetOwnerWindow(op, owner);
    /* Quiet, except when a file is too large for the bin and would be deleted for good. */
    DWORD flags = FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT | FOF_WANTNUKEWARNING | FOFX_ADDUNDORECORD | FOFX_RECYCLEONDELETE | FOFX_EARLYFAILURE;
    if (FAILED(IFileOperation_SetOperationFlags(op, flags))) goto done;
    if (FAILED(SHCreateItemFromParsingName(full, NULL, &IID_IShellItem, (void **)&item))) goto done;
    if (FAILED(IFileOperation_DeleteItem(op, item, &sink.base))) goto done;
    HRESULT ran = IFileOperation_PerformOperations(op);
    BOOL stopped = FALSE;
    IFileOperation_GetAnyOperationsAborted(op, &stopped);
    if (sink.refused) result = NO_TRASH_CODE;
    else if (SUCCEEDED(ran) && !stopped && GetFileAttributesW(full) == INVALID_FILE_ATTRIBUTES) result = 0;
done:
    if (item != NULL) IShellItem_Release(item);
    if (op != NULL) IFileOperation_Release(op);
    if (SUCCEEDED(com)) CoUninitialize();
    free(full);
    free(wide);
    return result;
}

int64_t ide_dialog_reveal(const uint8_t *path, uint64_t path_len) {
    int64_t result = FAILED_CODE;
    wchar_t *wide = to_wide(path, path_len);
    wchar_t *full = same_path(wide);
    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    LPITEMIDLIST item = full != NULL ? ILCreateFromPathW(full) : NULL;
    if (item != NULL && SUCCEEDED(SHOpenFolderAndSelectItems(item, 0, NULL, 0))) result = 0;
    if (item != NULL) ILFree(item);
    if (SUCCEEDED(com)) CoUninitialize();
    free(full);
    free(wide);
    return result;
}

/* 1 when the user chose light windows, 0 for dark ones, -1 when Windows does not say. */
int64_t ide_dialog_light(void) {
    DWORD light = 0;
    DWORD size = sizeof light;
    LSTATUS got = RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                               L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &light, &size);
    /* Windows shows light apps when nobody ever chose. */
    if (got == ERROR_FILE_NOT_FOUND) return 1;
    if (got != ERROR_SUCCESS) return -1;
    return light != 0 ? 1 : 0;
}

/* 1 when the user turned off animations, 0 when not, -1 when Windows does not say. */
int64_t ide_dialog_still(void) {
    BOOL moves = TRUE;
    if (!SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &moves, 0)) return -1;
    return moves ? 0 : 1;
}

/* Milliseconds, 0 when the text cursor should not blink, and -1 when the system does not say. */
int64_t ide_dialog_caret_beat(void) {
    UINT ms = GetCaretBlinkTime();
    if (ms == INFINITE) return 0;
    return ms == 0 ? -1 : (int64_t)ms;
}

/* Windows takes the icon from the program. */
int64_t ide_dialog_show_icon(void) { return -1; }

#define HIDDEN_BITS (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)

/* A full path, with what Windows wants in front of a long one. */
static wchar_t *long_path(const uint8_t *path, uint64_t len) {
    wchar_t *wide = to_wide(path, len);
    wchar_t *full = same_path(wide);
    free(wide);
    if (full == NULL || wcslen(full) < MAX_PATH || wcsncmp(full, L"\\\\?\\", 4) == 0 || wcsncmp(full, L"\\\\.\\", 4) == 0) return full;
    BOOL share = wcsncmp(full, L"\\\\", 2) == 0;
    wchar_t *any = calloc(wcslen(full) + 9u, sizeof *any);
    if (any != NULL) {
        wcscpy(any, share ? L"\\\\?\\UNC\\" : L"\\\\?\\");
        wcscat(any, share ? full + 2 : full);
    }
    free(full);
    return any;
}

/* Who may use a file. Must be freed with `free`. NULL when Windows does not say. */
static PSECURITY_DESCRIPTOR read_rules(const wchar_t *path) {
    DWORD need = 0;
    GetFileSecurityW(path, DACL_SECURITY_INFORMATION, NULL, 0, &need);
    if (need == 0) return NULL;
    PSECURITY_DESCRIPTOR held = calloc(1, need);
    if (held != NULL && !GetFileSecurityW(path, DACL_SECURITY_INFORMATION, held, need, &need)) { free(held); return NULL; }
    return held;
}

/* Whether files on the disk or share of `path` can have rules at all. Most USB sticks have none. */
static BOOL disk_has_rules(const wchar_t *path) {
    size_t n = wcslen(path) + 2u;
    wchar_t *root = calloc(n, sizeof *root);
    DWORD can = FILE_PERSISTENT_ACLS;
    if (root != NULL && GetVolumePathNameW(path, root, (DWORD)n)) GetVolumeInformationW(root, NULL, 0, NULL, NULL, &can, NULL, 0);
    free(root);
    return (can & FILE_PERSISTENT_ACLS) != 0;
}

static BOOL parts_of(PSECURITY_DESCRIPTOR held, PACL *rules, SECURITY_DESCRIPTOR_CONTROL *control) {
    BOOL there = FALSE;
    BOOL usual = FALSE;
    DWORD revision = 0;
    *rules = NULL;
    return GetSecurityDescriptorControl(held, control, &revision) && GetSecurityDescriptorDacl(held, &there, rules, &usual);
}

/* `but` are flags of a rule that may differ. */
static BOOL same_rules(PSECURITY_DESCRIPTOR a, PSECURITY_DESCRIPTOR b, BYTE but) {
    PACL x, y;
    SECURITY_DESCRIPTOR_CONTROL p, q;
    if (!parts_of(a, &x, &p) || !parts_of(b, &y, &q) || ((p ^ q) & SE_DACL_PROTECTED) != 0) return FALSE;
    /* No list lets everybody in, and an empty one nobody. */
    if (x == NULL || y == NULL) return x == y;
    if (x->AceCount != y->AceCount) return FALSE;
    for (DWORD i = 0; i < x->AceCount; i++) {
        void *r, *s;
        if (!GetAce(x, i, &r) || !GetAce(y, i, &s)) return FALSE;
        ACE_HEADER *g = r, *h = s;
        if (g->AceType != h->AceType || g->AceSize != h->AceSize || ((g->AceFlags ^ h->AceFlags) & ~but) != 0) return FALSE;
        if (memcmp(g + 1, h + 1, g->AceSize - sizeof *g) != 0) return FALSE;
    }
    return TRUE;
}

/* Whether `held`, the rules of `path`, are what any new file in its folder gets. Not every rule from a folder is
 * marked as inherited: in a folder that was never marked itself, as on many second disks, none is. */
static BOOL rules_of_folder(const wchar_t *path, PSECURITY_DESCRIPTOR held) {
    const wchar_t *cut = wcsrchr(path, L'\\');
    wchar_t *folder = cut == NULL ? NULL : calloc((size_t)(cut - path) + 2u, sizeof *folder);
    if (folder == NULL) return FALSE;
    /* With the backslash, which the root of a disk needs. */
    memcpy(folder, path, ((size_t)(cut - path) + 1u) * sizeof *folder);
    PSECURITY_DESCRIPTOR above = read_rules(folder);
    PSECURITY_DESCRIPTOR fresh = NULL;
    HANDLE me = NULL;
    GENERIC_MAPPING rights = { FILE_GENERIC_READ, FILE_GENERIC_WRITE, FILE_GENERIC_EXECUTE, FILE_ALL_ACCESS };
    BOOL same = above != NULL && OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &me)
             && CreatePrivateObjectSecurityEx(above, NULL, &fresh, NULL, FALSE, SEF_AVOID_PRIVILEGE_CHECK | SEF_AVOID_OWNER_CHECK, me, &rights)
             && same_rules(held, fresh, INHERITED_ACE);
    if (fresh != NULL) DestroyPrivateObjectSecurity(&fresh);
    if (me != NULL) CloseHandle(me);
    free(above);
    free(folder);
    return same;
}

/* 1 when the file is hidden, or when it has other rules about who may use it than its folder gives. */
int64_t ide_dialog_own_rules(const uint8_t *path, uint64_t path_len) {
    wchar_t *file = long_path(path, path_len);
    int64_t own = FAILED_CODE;
    if (file == NULL) return own;
    DWORD bits = GetFileAttributesW(file);
    if (bits != INVALID_FILE_ATTRIBUTES && (bits & HIDDEN_BITS) != 0) own = 1;
    else if (bits != INVALID_FILE_ATTRIBUTES && !disk_has_rules(file)) own = 0;
    else if (bits != INVALID_FILE_ATTRIBUTES) {
        PSECURITY_DESCRIPTOR held = read_rules(file);
        PACL rules;
        SECURITY_DESCRIPTOR_CONTROL control;
        if (held != NULL && parts_of(held, &rules, &control)) {
            own = rules == NULL || (control & SE_DACL_PROTECTED) != 0 ? 1 : 0;
            for (DWORD i = 0; own == 0 && i < rules->AceCount; i++) {
                void *rule;
                if (!GetAce(rules, i, &rule) || (((ACE_HEADER *)rule)->AceFlags & INHERITED_ACE) == 0) own = 1;
            }
            if (own == 1 && rules != NULL && (control & SE_DACL_PROTECTED) == 0 && rules_of_folder(file, held)) own = 0;
        }
        free(held);
    }
    free(file);
    return own;
}

/* Whether another file may be put in the place of `path`, or it may be deleted, which needs the same right. */
static BOOL replaceable(const wchar_t *path) {
    HANDLE h = CreateFileW(path, DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return GetLastError() != ERROR_ACCESS_DENIED;
    CloseHandle(h);
    return TRUE;
}

/* The last error of Windows, as a code for dialogs.blood. */
static int64_t last_error(void) {
    switch (GetLastError()) {
    case ERROR_ACCESS_DENIED: case ERROR_WRITE_PROTECT: case ERROR_NETWORK_ACCESS_DENIED: return ERRNO_CODE - 13; /* EACCES */
    case ERROR_FILE_NOT_FOUND: case ERROR_PATH_NOT_FOUND: case ERROR_BAD_NETPATH: return ERRNO_CODE - 2; /* ENOENT */
    case ERROR_SHARING_VIOLATION: case ERROR_LOCK_VIOLATION: return ERRNO_CODE - 16; /* EBUSY */
    case ERROR_DISK_FULL: case ERROR_HANDLE_DISK_FULL: case ERROR_DISK_QUOTA_EXCEEDED: return ERRNO_CODE - 28; /* ENOSPC */
    default: return ERRNO_CODE - 5; /* EIO */
    }
}

/* Makes the empty file `to`, which must not exist, with exactly the rules and the hidden bits of `from`.
 * Leaves nothing behind when that does not work. RULES_CODE means that it can't have these rules, or could
 * not be put in the place of another file with them. */
int64_t ide_dialog_make_alike(const uint8_t *from, uint64_t from_len, const uint8_t *to, uint64_t to_len) {
    wchar_t *old = long_path(from, from_len);
    wchar_t *file = long_path(to, to_len);
    int64_t result = ERRNO_CODE - 5;
    DWORD bits = old == NULL ? INVALID_FILE_ATTRIBUTES : GetFileAttributesW(old);
    if (old != NULL && bits == INVALID_FILE_ATTRIBUTES) result = last_error();
    if (file != NULL && bits != INVALID_FILE_ATTRIBUTES) {
        BOOL ruled = disk_has_rules(old);
        BOOL can = replaceable(old);
        PSECURITY_DESCRIPTOR held = ruled ? read_rules(old) : NULL;
        SECURITY_ATTRIBUTES made = { sizeof made, held, FALSE };
        DWORD hide = (bits & HIDDEN_BITS) != 0 ? bits & HIDDEN_BITS : FILE_ATTRIBUTE_NORMAL;
        /* Nobody else can open it before its rules are right. DELETE, so that it can always be taken away. */
        HANDLE h = !can || (ruled && held == NULL) ? INVALID_HANDLE_VALUE
                 : CreateFileW(file, GENERIC_WRITE | DELETE, 0, held == NULL ? NULL : &made, CREATE_NEW, hide, NULL);
        /* Without its rules it could not be replaced either, so there is nothing to ask. */
        if (!can) result = ERRNO_CODE - 13; /* EACCES */
        else if (h == INVALID_HANDLE_VALUE) result = ruled && held == NULL ? RULES_CODE : last_error();
        else {
            BOOL ok = TRUE;
            result = RULES_CODE;
            if (ruled) {
                PACL rules;
                SECURITY_DESCRIPTOR_CONTROL control = 0;
                /* Making a file marks its rules anew; this writes them as they were. */
                if (parts_of(held, &rules, &control) && (control & SE_DACL_AUTO_INHERITED) != 0) SetSecurityDescriptorControl(held, SE_DACL_AUTO_INHERIT_REQ, SE_DACL_AUTO_INHERIT_REQ);
                SetFileSecurityW(file, DACL_SECURITY_INFORMATION, held);
                PSECURITY_DESCRIPTOR now = read_rules(file);
                ok = now != NULL && same_rules(held, now, 0);
                free(now);
            }
            if (ok) ok = (GetFileAttributesW(file) & HIDDEN_BITS) == (bits & HIDDEN_BITS);
            if (!ok) {
                FILE_DISPOSITION_INFO gone = { TRUE };
                SetFileInformationByHandle(h, FileDispositionInfo, &gone, sizeof gone);
            }
            CloseHandle(h);
            /* It must be possible to put it in the old one's place, or to take it away again. */
            if (ok) {
                /* A virus scanner may look at a new file for a moment. */
                for (int i = 0; i < 5; i++) {
                    h = CreateFileW(file, GENERIC_WRITE | DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
                    if (h != INVALID_HANDLE_VALUE || GetLastError() != ERROR_SHARING_VIOLATION) break;
                    Sleep(8);
                }
                if (h == INVALID_HANDLE_VALUE && GetLastError() != ERROR_ACCESS_DENIED) result = last_error();
                if (h != INVALID_HANDLE_VALUE) {
                    CloseHandle(h);
                    result = 0;
                } else {
                    /* The one who made a file may always change its rules, here to none, which lets everybody in. */
                    SECURITY_DESCRIPTOR open;
                    if (InitializeSecurityDescriptor(&open, SECURITY_DESCRIPTOR_REVISION) && SetSecurityDescriptorDacl(&open, TRUE, NULL, FALSE)) SetFileSecurityW(file, DACL_SECURITY_INFORMATION, &open);
                    DeleteFileW(file);
                }
            }
        }
        free(held);
    }
    free(file);
    free(old);
    return result;
}

/* Files dropped on the window. The window library does not know WM_DROPFILES, so its window procedure is
 * wrapped. Everything here runs on the thread that owns the window. */
static HWND drop_window;
static WNDPROC drop_next;
static uint8_t *drop_paths;
static uint64_t drop_used;

static void keep_dropped(HDROP drop) {
    UINT count = DragQueryFileW(drop, 0xFFFFFFFFu, NULL, 0);
    for (UINT i = 0; i < count; i++) {
        UINT chars = DragQueryFileW(drop, i, NULL, 0);
        wchar_t *path = calloc((size_t)chars + 1u, sizeof *path);
        if (path == NULL) return;
        if (DragQueryFileW(drop, i, path, chars + 1u) > 0) {
            /* A UTF-16 unit takes at most three bytes. */
            uint64_t cap = drop_used + (uint64_t)chars * 3u + 1u;
            uint8_t *more = realloc(drop_paths, (size_t)cap);
            if (more != NULL) {
                drop_paths = more;
                put_path(drop_paths, cap, &drop_used, NULL, path);
            }
        }
        free(path);
    }
}

/* Text dropped on the window: where, in pixels from the corner of its inside, and what, as UTF-8. */
static RECT text_room;
static uint8_t *text_bytes;
static uint64_t text_used;
static POINT text_at;
/* What is dragged now, and the window library that Windows' drag and drop needs. */
static BOOL drag_files;
static BOOL drag_text;
static BOOL drag_ready;
/* More than anybody drags on purpose. */
#define MAX_TEXT 67108864u

static BOOL has_format(IDataObject *data, CLIPFORMAT format) {
    FORMATETC want = {format, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
    return IDataObject_QueryGetData(data, &want) == S_OK;
}

static BOOL keep_text(HGLOBAL held, POINT at) {
    const wchar_t *text = GlobalLock(held);
    BOOL kept = FALSE;
    if (text == NULL) return FALSE;
    /* It ends with a NUL, unless the other program got that wrong. */
    size_t chars = wcsnlen(text, GlobalSize(held) / sizeof *text);
    int n = chars == 0 || chars > MAX_TEXT / 3u ? 0 : WideCharToMultiByte(CP_UTF8, 0, text, (int)chars, NULL, 0, NULL, NULL);
    uint8_t *bytes = n > 0 ? malloc((size_t)n) : NULL;
    if (bytes != NULL && WideCharToMultiByte(CP_UTF8, 0, text, (int)chars, (char *)bytes, n, NULL, NULL) == n) {
        free(text_bytes);
        text_bytes = bytes;
        text_used = (uint64_t)n;
        text_at = at;
        kept = TRUE;
    } else free(bytes);
    GlobalUnlock(held);
    return kept;
}

/* The other program keeps its text: it is copied, never moved. */
static DWORD drop_effect(POINTL screen, DWORD allowed, POINT *inside) {
    POINT at = {screen.x, screen.y};
    ScreenToClient(drop_window, &at);
    *inside = at;
    /* A dialog of ours is open, and what is dropped now would come after it. */
    if (!IsWindowEnabled(drop_window)) return DROPEFFECT_NONE;
    if (drag_files) return (allowed & DROPEFFECT_COPY) != 0 ? DROPEFFECT_COPY : allowed & DROPEFFECT_LINK;
    return drag_text && (allowed & DROPEFFECT_COPY) != 0 && PtInRect(&text_room, at) ? DROPEFFECT_COPY : DROPEFFECT_NONE;
}

static HRESULT STDMETHODCALLTYPE target_query(IDropTarget *self, REFIID id, void **out) {
    if (out == NULL) return E_POINTER;
    *out = IsEqualIID(id, &IID_IUnknown) || IsEqualIID(id, &IID_IDropTarget) ? self : NULL;
    return *out == NULL ? E_NOINTERFACE : S_OK;
}

/* It lives as long as the program. */
static ULONG STDMETHODCALLTYPE target_count(IDropTarget *self) { (void)self; return 1; }

static HRESULT STDMETHODCALLTYPE target_enter(IDropTarget *self, IDataObject *data, DWORD keys, POINTL at, DWORD *effect) {
    (void)self; (void)keys;
    POINT inside;
    drag_files = has_format(data, CF_HDROP);
    drag_text = !drag_files && has_format(data, CF_UNICODETEXT);
    *effect = drop_effect(at, *effect, &inside);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE target_over(IDropTarget *self, DWORD keys, POINTL at, DWORD *effect) {
    (void)self; (void)keys;
    POINT inside;
    *effect = drop_effect(at, *effect, &inside);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE target_leave(IDropTarget *self) {
    (void)self;
    drag_files = drag_text = FALSE;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE target_drop(IDropTarget *self, IDataObject *data, DWORD keys, POINTL at, DWORD *effect) {
    POINT inside;
    /* Some programs offer something else in the end than they did before. */
    target_enter(self, data, keys, at, effect);
    drop_effect(at, *effect, &inside);
    if (*effect != DROPEFFECT_NONE) {
        FORMATETC want = {drag_files ? CF_HDROP : CF_UNICODETEXT, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
        STGMEDIUM got = {0};
        if (SUCCEEDED(IDataObject_GetData(data, &want, &got))) {
            BOOL there = got.tymed == TYMED_HGLOBAL && got.hGlobal != NULL;
            if (there && drag_files) keep_dropped((HDROP)got.hGlobal);
            else if (!there || !keep_text(got.hGlobal, inside)) *effect = DROPEFFECT_NONE;
            ReleaseStgMedium(&got);
            SetForegroundWindow(drop_window);
            /* So that the app looks at once. */
            PostMessageW(drop_window, WM_NULL, 0, 0);
        } else *effect = DROPEFFECT_NONE;
    }
    drag_files = drag_text = FALSE;
    return S_OK;
}

static IDropTargetVtbl target_calls = {target_query, target_count, target_count, target_enter, target_over, target_leave, target_drop};
static IDropTarget drop_target = {&target_calls};

static LRESULT CALLBACK drop_proc(HWND window, UINT message, WPARAM wide, LPARAM low) {
    WNDPROC next = drop_next;
    if (message == WM_DROPFILES) {
        keep_dropped((HDROP)wide);
        DragFinish((HDROP)wide);
        SetForegroundWindow(window);
        return 0;
    }
    if (message == WM_DESTROY && drag_ready) {
        RevokeDragDrop(window);
        OleUninitialize();
        drag_ready = FALSE;
    }
    if (message == WM_NCDESTROY) {
        drop_window = NULL;
        SetWindowLongPtrW(window, GWLP_WNDPROC, (LONG_PTR)next);
    }
    return CallWindowProcW(next, window, message, wide, low);
}

static BOOL CALLBACK find_main(HWND window, LPARAM found) {
    wchar_t name[32];
    if (GetClassNameW(window, name, 32) == 0 || wcscmp(name, L"BloodUiWindowClass") != 0) return TRUE;
    if (!IsWindowVisible(window) || GetWindow(window, GW_OWNER) != NULL) return TRUE;
    *(HWND *)found = window;
    return FALSE;
}

static HWND main_window(void) {
    HWND window = drop_window;
    if (window == NULL) EnumThreadWindows(GetCurrentThreadId(), find_main, (LPARAM)&window);
    return window;
}

/* Where the window is when it is not maximized: left, top, right and bottom, and then whether it is
 * maximized. Every number takes four bytes, the lowest first. Returns 0 without a window,
 * and while it fills the whole screen. */
int64_t ide_dialog_place(uint8_t *out, uint64_t out_cap) {
    WINDOWPLACEMENT place = {.length = sizeof place};
    HWND window = main_window();
    if (window == NULL) return 0;
    /* Without a frame it fills the screen after F11, and Windows takes that for its normal size. */
    if ((GetWindowLongPtrW(window, GWL_STYLE) & WS_THICKFRAME) == 0) return 0;
    if (out_cap < 20u || !GetWindowPlacement(window, &place)) return FAILED_CODE;
    RECT r = place.rcNormalPosition;
    /* A minimized window comes back the way it was before. */
    BOOL large = place.showCmd == SW_SHOWMAXIMIZED || (place.showCmd == SW_SHOWMINIMIZED && (place.flags & WPF_RESTORETOMAXIMIZED) != 0);
    int32_t numbers[5] = {r.left, r.top, r.right, r.bottom, large ? 1 : 0};
    memcpy(out, numbers, sizeof numbers);
    return 20;
}

struct others { HWND self; RECT rect; BOOL taken; };

static BOOL CALLBACK same_place(HWND window, LPARAM about) {
    struct others *o = (struct others *)about;
    wchar_t name[32];
    WINDOWPLACEMENT place = {.length = sizeof place};
    if (window == o->self || !IsWindowVisible(window)) return TRUE;
    if (GetClassNameW(window, name, 32) == 0 || wcscmp(name, L"BloodUiWindowClass") != 0) return TRUE;
    if (!GetWindowPlacement(window, &place) || place.rcNormalPosition.left != o->rect.left || place.rcNormalPosition.top != o->rect.top) return TRUE;
    o->taken = TRUE;
    return FALSE;
}

/* Puts the window where an earlier one was, but never where nobody could reach it. Returns 0 without a
 * window, and 1 when it is done. */
int64_t ide_dialog_put(int64_t left, int64_t top, int64_t right, int64_t bottom, int64_t maximized) {
    HWND window = main_window();
    if (window == NULL) return 0;
    const int64_t most = 100000;
    if (left < -most || top < -most || right > most || bottom > most || right - left < 100 || bottom - top < 100) return FAILED_CODE;
    WINDOWPLACEMENT place = {.length = sizeof place};
    if (!GetWindowPlacement(window, &place)) return FAILED_CODE;
    struct others o = {.self = window, .rect = {(LONG)left, (LONG)top, (LONG)right, (LONG)bottom}};
    /* A second window does not hide the first. */
    for (int i = 0; i < 20; i++) {
        o.taken = FALSE;
        EnumWindows(same_place, (LPARAM)&o);
        if (!o.taken) break;
        OffsetRect(&o.rect, 32, 32);
    }
    MONITORINFO screen = {.cbSize = sizeof screen};
    /* The screen with the title bar, or else the one with the most of the window. */
    RECT title = o.rect;
    title.bottom = title.top + 32;
    HMONITOR monitor = MonitorFromRect(&title, MONITOR_DEFAULTTONULL);
    if (monitor == NULL) monitor = MonitorFromRect(&o.rect, MONITOR_DEFAULTTONULL);
    if (monitor != NULL && GetMonitorInfoW(monitor, &screen)) {
        RECT work = screen.rcWork;
        /* These numbers count from where the taskbar leaves room, and not from the edge of the screen. */
        LONG dx = work.left - screen.rcMonitor.left, dy = work.top - screen.rcMonitor.top;
        OffsetRect(&o.rect, dx, dy);
        /* Not larger than the screen, unless it reaches onto the next one. */
        POINT side = {o.rect.right - 1, o.rect.top + 16}, foot = {o.rect.left + 16, o.rect.bottom - 1};
        if (o.rect.right - o.rect.left > work.right - work.left && MonitorFromPoint(side, MONITOR_DEFAULTTONULL) == NULL) o.rect.right = o.rect.left + work.right - work.left;
        if (o.rect.bottom - o.rect.top > work.bottom - work.top && MonitorFromPoint(foot, MONITOR_DEFAULTTONULL) == NULL) o.rect.bottom = o.rect.top + work.bottom - work.top;
        LONG w = o.rect.right - o.rect.left;
        /* Enough of the title bar stays on that screen to take hold of it. */
        if (o.rect.top > work.bottom - 60) OffsetRect(&o.rect, 0, work.bottom - 60 - o.rect.top);
        if (o.rect.top < work.top) OffsetRect(&o.rect, 0, work.top - o.rect.top);
        if (o.rect.left > work.right - 160) OffsetRect(&o.rect, work.right - 160 - o.rect.left, 0);
        if (o.rect.left + w < work.left + 240) OffsetRect(&o.rect, work.left + 240 - o.rect.left - w, 0);
        OffsetRect(&o.rect, -dx, -dy);
        place.rcNormalPosition = o.rect;
    }
    /* That screen is gone: the window stays where a new one goes. */
    place.flags = 0;
    place.showCmd = maximized != 0 ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL;
    if (!SetWindowPlacement(window, &place)) return FAILED_CODE;
    /* A screen with another scaling changes the size on the way there, and the second time it does not. */
    WINDOWPLACEMENT now = {.length = sizeof now};
    if (GetWindowPlacement(window, &now) && !EqualRect(&now.rcNormalPosition, &place.rcNormalPosition)) SetWindowPlacement(window, &place);
    return 1;
}

/* Paths dropped since the last call, each followed by a NUL. With too little room in `out` nothing is
 * taken, and the room that is needed comes back. The first call with a window on screen lets files in. */
int64_t ide_dialog_dropped(uint8_t *out, uint64_t out_cap) {
    if (drop_window == NULL) {
        HWND window = main_window();
        if (window == NULL) return 0;
        drop_next = (WNDPROC)GetWindowLongPtrW(window, GWLP_WNDPROC);
        if (drop_next == NULL || SetWindowLongPtrW(window, GWLP_WNDPROC, (LONG_PTR)drop_proc) == 0) return FAILED_CODE;
        drop_window = window;
        /* Without the newer way, which also takes text, files still come as a message. */
        if (SUCCEEDED(OleInitialize(NULL))) {
            drag_ready = SUCCEEDED(RegisterDragDrop(window, &drop_target));
            if (!drag_ready) OleUninitialize();
        }
        DragAcceptFiles(window, TRUE);
    }
    uint64_t used = drop_used;
    if (used == 0 || used > out_cap) return (int64_t)used;
    memcpy(out, drop_paths, (size_t)used);
    free(drop_paths);
    drop_paths = NULL;
    drop_used = 0;
    return (int64_t)used;
}

/* Where text may be dropped, in pixels from the corner of the window's inside. Nowhere when it is empty. */
int64_t ide_dialog_text_room(int64_t left, int64_t top, int64_t right, int64_t bottom) {
    text_room = (RECT){(LONG)left, (LONG)top, (LONG)right, (LONG)bottom};
    return 0;
}

/* Text dropped since the last call: how far it is from the left and the top, four bytes each with the lowest
 * first, and then the text. With too little room in `out` it stays, and the room that is needed comes back. */
int64_t ide_dialog_dropped_text(uint8_t *out, uint64_t out_cap) {
    if (text_bytes == NULL) return 0;
    uint64_t need = text_used + 8u;
    if (need > out_cap) return (int64_t)need;
    int32_t at[2] = {text_at.x, text_at.y};
    memcpy(out, at, sizeof at);
    memcpy(out + 8, text_bytes, (size_t)text_used);
    free(text_bytes);
    text_bytes = NULL;
    text_used = 0;
    return (int64_t)need;
}
