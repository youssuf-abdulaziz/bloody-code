/* The Windows open and save dialogs. Both return the number of UTF-8 bytes written to `out`: each path
 * followed by a NUL. 0 means cancelled and -2 means failed; see dialogs.blood. */
#define COBJMACROS
#include <windows.h>
#include <commdlg.h>
#include <initguid.h>
#include <objbase.h>
#include <shobjidl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define FAILED_CODE (-2)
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
