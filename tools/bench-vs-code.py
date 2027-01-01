"""Start time, memory and size on disk of two editors, measured the same way.

Windows 11, Python 3.10 or newer, standard library only.

  python bench-vs-code.py --work NEW_FOLDER --bloody BLOODY_EXE --code CODE_EXE
                  --phase probe|start|memory|size

Both editors run on a separate desktop that is never shown, and in a job object,
so that only processes this script started are measured and ended.

VS Code still adds the test folder to the recent list of its taskbar icon, in
%APPDATA%\\Microsoft\\Windows\\Recent\\CustomDestinations. Copy that folder before, and
put the changed file back afterwards.
"""
import argparse
import ctypes as C
import ctypes.wintypes as W
import json
import os
import statistics
import struct
import time
import zlib

k32 = C.WinDLL("kernel32", use_last_error=True)
u32 = C.WinDLL("user32", use_last_error=True)
g32 = C.WinDLL("gdi32", use_last_error=True)
psapi = C.WinDLL("psapi", use_last_error=True)

DESKTOP = "editor-bench-%d" % os.getpid()
START_TIMEOUT = 60.0
IDLE_SECONDS = 30.0
PAUSE = 4.0


class STARTUPINFO(C.Structure):
    _fields_ = [("cb", W.DWORD), ("lpReserved", W.LPWSTR), ("lpDesktop", W.LPWSTR),
                ("lpTitle", W.LPWSTR), ("dwX", W.DWORD), ("dwY", W.DWORD),
                ("dwXSize", W.DWORD), ("dwYSize", W.DWORD), ("dwXCountChars", W.DWORD),
                ("dwYCountChars", W.DWORD), ("dwFillAttribute", W.DWORD),
                ("dwFlags", W.DWORD), ("wShowWindow", W.WORD), ("cbReserved2", W.WORD),
                ("lpReserved2", C.c_void_p), ("hStdInput", W.HANDLE),
                ("hStdOutput", W.HANDLE), ("hStdError", W.HANDLE)]


class PROCESS_INFORMATION(C.Structure):
    _fields_ = [("hProcess", W.HANDLE), ("hThread", W.HANDLE),
                ("dwProcessId", W.DWORD), ("dwThreadId", W.DWORD)]


class JOB_BASIC(C.Structure):
    _fields_ = [("PerProcessUserTimeLimit", C.c_int64), ("PerJobUserTimeLimit", C.c_int64),
                ("LimitFlags", W.DWORD), ("MinimumWorkingSetSize", C.c_size_t),
                ("MaximumWorkingSetSize", C.c_size_t), ("ActiveProcessLimit", W.DWORD),
                ("Affinity", C.c_size_t), ("PriorityClass", W.DWORD),
                ("SchedulingClass", W.DWORD)]


class JOB_EXT(C.Structure):
    _fields_ = [("Basic", JOB_BASIC), ("IoInfo", C.c_uint64 * 6),
                ("ProcessMemoryLimit", C.c_size_t), ("JobMemoryLimit", C.c_size_t),
                ("PeakProcessMemoryUsed", C.c_size_t), ("PeakJobMemoryUsed", C.c_size_t)]


class JOB_PIDS(C.Structure):
    _fields_ = [("Assigned", W.DWORD), ("InList", W.DWORD), ("Pids", C.c_size_t * 512)]


class MEM_EX2(C.Structure):  # PROCESS_MEMORY_COUNTERS_EX2
    _fields_ = [("cb", W.DWORD), ("PageFaultCount", W.DWORD),
                ("PeakWorkingSetSize", C.c_size_t), ("WorkingSetSize", C.c_size_t),
                ("QuotaPeakPagedPoolUsage", C.c_size_t), ("QuotaPagedPoolUsage", C.c_size_t),
                ("QuotaPeakNonPagedPoolUsage", C.c_size_t),
                ("QuotaNonPagedPoolUsage", C.c_size_t), ("PagefileUsage", C.c_size_t),
                ("PeakPagefileUsage", C.c_size_t), ("PrivateUsage", C.c_size_t),
                ("PrivateWorkingSetSize", C.c_size_t), ("SharedCommitUsage", C.c_uint64)]


class PROCESSENTRY32(C.Structure):
    _fields_ = [("dwSize", W.DWORD), ("cntUsage", W.DWORD), ("th32ProcessID", W.DWORD),
                ("th32DefaultHeapID", C.c_size_t), ("th32ModuleID", W.DWORD),
                ("cntThreads", W.DWORD), ("th32ParentProcessID", W.DWORD),
                ("pcPriClassBase", W.LONG), ("dwFlags", W.DWORD),
                ("szExeFile", W.WCHAR * 260)]


class BITMAPINFOHEADER(C.Structure):
    _fields_ = [("biSize", W.DWORD), ("biWidth", W.LONG), ("biHeight", W.LONG),
                ("biPlanes", W.WORD), ("biBitCount", W.WORD), ("biCompression", W.DWORD),
                ("biSizeImage", W.DWORD), ("biXPelsPerMeter", W.LONG),
                ("biYPelsPerMeter", W.LONG), ("biClrUsed", W.DWORD),
                ("biClrImportant", W.DWORD)]


ENUMPROC = C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)


def proto(fn, res, *args):
    fn.restype, fn.argtypes = res, args


proto(u32.CreateDesktopW, W.HANDLE, W.LPCWSTR, W.LPCWSTR, C.c_void_p, W.DWORD, W.DWORD, C.c_void_p)
proto(u32.SetThreadDesktop, W.BOOL, W.HANDLE)
proto(u32.CloseDesktop, W.BOOL, W.HANDLE)
proto(u32.EnumDesktopWindows, W.BOOL, W.HANDLE, ENUMPROC, W.LPARAM)
proto(u32.GetWindowThreadProcessId, W.DWORD, W.HWND, C.POINTER(W.DWORD))
proto(u32.IsWindowVisible, W.BOOL, W.HWND)
proto(u32.GetWindow, W.HWND, W.HWND, W.UINT)
proto(u32.GetWindowRect, W.BOOL, W.HWND, C.POINTER(W.RECT))
proto(u32.PrintWindow, W.BOOL, W.HWND, W.HDC, W.UINT)
proto(u32.PostMessageW, W.BOOL, W.HWND, W.UINT, W.WPARAM, W.LPARAM)
proto(u32.GetDpiForWindow, W.UINT, W.HWND)
proto(u32.SetProcessDpiAwarenessContext, W.BOOL, C.c_void_p)
proto(g32.CreateCompatibleDC, W.HDC, W.HDC)
proto(g32.CreateDIBSection, W.HBITMAP, W.HDC, C.c_void_p, W.UINT, C.POINTER(C.c_void_p), W.HANDLE, W.DWORD)
proto(g32.SelectObject, W.HGDIOBJ, W.HDC, W.HGDIOBJ)
proto(g32.DeleteObject, W.BOOL, W.HGDIOBJ)
proto(g32.DeleteDC, W.BOOL, W.HDC)
proto(k32.CreateJobObjectW, W.HANDLE, C.c_void_p, W.LPCWSTR)
proto(k32.SetInformationJobObject, W.BOOL, W.HANDLE, C.c_int, C.c_void_p, W.DWORD)
proto(k32.QueryInformationJobObject, W.BOOL, W.HANDLE, C.c_int, C.c_void_p, W.DWORD, C.c_void_p)
proto(k32.AssignProcessToJobObject, W.BOOL, W.HANDLE, W.HANDLE)
proto(k32.TerminateJobObject, W.BOOL, W.HANDLE, W.UINT)
proto(k32.CreateProcessW, W.BOOL, W.LPCWSTR, W.LPWSTR, C.c_void_p, C.c_void_p, W.BOOL,
      W.DWORD, C.c_void_p, W.LPCWSTR, C.c_void_p, C.c_void_p)
proto(k32.TerminateProcess, W.BOOL, W.HANDLE, W.UINT)
proto(k32.ResumeThread, W.DWORD, W.HANDLE)
proto(k32.CloseHandle, W.BOOL, W.HANDLE)
proto(k32.OpenProcess, W.HANDLE, W.DWORD, W.BOOL, W.DWORD)
proto(k32.CreateToolhelp32Snapshot, W.HANDLE, W.DWORD, W.DWORD)
proto(k32.Process32FirstW, W.BOOL, W.HANDLE, C.c_void_p)
proto(k32.Process32NextW, W.BOOL, W.HANDLE, C.c_void_p)
proto(psapi.GetProcessMemoryInfo, W.BOOL, W.HANDLE, C.c_void_p, W.DWORD)


def check(ok):
    if not ok:
        raise C.WinError(C.get_last_error())
    return ok


class App:
    """One started editor: its job, its process handle and its windows."""

    def __init__(self, desk, argv, cwd):
        self.desk = desk
        self.job = check(k32.CreateJobObjectW(None, None))
        limits = JOB_EXT()
        limits.Basic.LimitFlags = 0x2000  # KILL_ON_JOB_CLOSE
        check(k32.SetInformationJobObject(self.job, 9, C.byref(limits), C.sizeof(limits)))
        env = {k: v for k, v in os.environ.items()
               if not k.upper().startswith(("VSCODE_", "ELECTRON_", "NODE_", "CHROME_"))}
        block = C.create_unicode_buffer("".join("%s=%s\0" % kv for kv in sorted(env.items())) + "\0")
        si = STARTUPINFO(cb=C.sizeof(STARTUPINFO), lpDesktop="WinSta0\\" + DESKTOP)
        pi = PROCESS_INFORMATION()
        line = C.create_unicode_buffer(" ".join('"%s"' % a for a in argv))
        self.t0 = time.perf_counter()
        # Suspended only until it is in the job; the clock already runs.
        check(k32.CreateProcessW(argv[0], line, None, None, False, 0x4 | 0x400,
                                 block, cwd, C.byref(si), C.byref(pi)))
        in_job = k32.AssignProcessToJobObject(self.job, pi.hProcess)
        if not in_job:
            k32.TerminateProcess(pi.hProcess, 1)
            check(in_job)
        k32.ResumeThread(pi.hThread)
        k32.CloseHandle(pi.hThread)
        self.handle, self.pid = pi.hProcess, pi.dwProcessId

    def pids(self):
        info = JOB_PIDS()
        check(k32.QueryInformationJobObject(self.job, 3, C.byref(info), C.sizeof(info), None))
        return [int(info.Pids[i]) for i in range(info.InList)]

    def windows(self):
        mine, found = set(self.pids()), []

        def visit(hwnd, _):
            pid = W.DWORD()
            u32.GetWindowThreadProcessId(hwnd, C.byref(pid))
            if pid.value in mine and u32.IsWindowVisible(hwnd) and not u32.GetWindow(hwnd, 4):
                r = W.RECT()
                u32.GetWindowRect(hwnd, C.byref(r))
                if r.right - r.left >= 400 and r.bottom - r.top >= 300:
                    found.append((hwnd, r.right - r.left, r.bottom - r.top))
            return True

        u32.EnumDesktopWindows(self.desk, ENUMPROC(visit), 0)
        return found

    def close(self):
        """Ask the windows to close, as the X button does; then end what is left."""
        for hwnd, _, _ in self.windows():
            u32.PostMessageW(hwnd, 0x10, 0, 0)
        end = time.perf_counter() + 10
        while self.pids() and time.perf_counter() < end:
            time.sleep(0.1)
        clean = not self.pids()
        k32.TerminateJobObject(self.job, 1)
        k32.CloseHandle(self.handle)
        k32.CloseHandle(self.job)
        return clean


class Shot:
    def __init__(self, hwnd, w, h):
        self.w, self.h = w, h
        dc = g32.CreateCompatibleDC(None)
        head = BITMAPINFOHEADER(C.sizeof(BITMAPINFOHEADER), w, -h, 1, 32, 0, 0, 0, 0, 0, 0)
        bits = C.c_void_p()
        bmp = check(g32.CreateDIBSection(dc, C.byref(head), 0, C.byref(bits), None, 0))
        old = g32.SelectObject(dc, bmp)
        self.ok = bool(u32.PrintWindow(hwnd, dc, 2))  # PW_RENDERFULLCONTENT
        g32.GdiFlush()
        self.data = C.string_at(bits, w * h * 4)
        g32.SelectObject(dc, old)
        g32.DeleteObject(bmp)
        g32.DeleteDC(dc)

    def text_lines(self):
        """Lines of text in the middle of the window, where both editors show the file.

        In a fixed part of the window: the commonest green value is the background; a
        row of pixels counts when over 4 % of it differs clearly from that; a line of
        text is a group of such rows with an empty row before and after it.
        """
        x0, x1 = int(self.w * .36), int(self.w * .60)
        y0, y1 = int(self.h * .30), int(self.h * .70)
        rows = [self.data[(y * self.w + x0) * 4 + 1:(y * self.w + x1) * 4 + 1:4]
                for y in range(y0, y1)]
        area = b"".join(rows)[::13]  # a sample is enough to find the background
        back = max(set(area), key=area.count)
        table = bytes(1 if abs(v - back) > 40 else 0 for v in range(256))
        lines, run, empty_before = 0, 0, False
        for row in rows:
            if row.translate(table).count(1) > .04 * (x1 - x0):
                run += 1
            else:
                if empty_before and 4 <= run <= 40:
                    lines += 1
                run, empty_before = 0, True
        return lines

    def png(self, path):
        raw = bytearray()
        for y in range(self.h):
            row = self.data[y * self.w * 4:(y + 1) * self.w * 4]
            rgb = bytearray(self.w * 3)
            rgb[0::3], rgb[1::3], rgb[2::3] = row[2::4], row[1::4], row[0::4]
            raw += b"\0" + rgb

        def chunk(kind, body):
            return (struct.pack(">I", len(body)) + kind + body +
                    struct.pack(">I", zlib.crc32(kind + body)))
        with open(path, "wb") as f:
            f.write(b"\x89PNG\r\n\x1a\n" +
                    chunk(b"IHDR", struct.pack(">IIBBBBB", self.w, self.h, 8, 2, 0, 0, 0)) +
                    chunk(b"IDAT", zlib.compress(bytes(raw), 6)) + chunk(b"IEND", b""))


MIN_LINES = 8


def wait_for_text(app):
    """Polls until the text is drawn. Returns times in ms, and the capture that shows it."""
    visible, last, polls = None, app.t0, 0
    while time.perf_counter() - app.t0 < START_TIMEOUT:
        for hwnd, w, h in app.windows():
            if visible is None:
                visible = (time.perf_counter() - app.t0) * 1000
            shot = Shot(hwnd, w, h)
            now = time.perf_counter()  # the capture is taken; the analysis is not counted
            polls += 1
            if shot.ok and shot.text_lines() >= MIN_LINES:
                return {"text_ms": round((now - app.t0) * 1000, 1),
                        "window_ms": round(visible, 1),
                        "since_previous_poll_ms": round((now - last) * 1000, 1),
                        "polls": polls, "window": [w, h],
                        "dpi": u32.GetDpiForWindow(hwnd)}, shot
            last = now
        time.sleep(0.002)
    return {"text_ms": None, "window_ms": visible, "polls": polls}, None


def descendants(root):
    snap = k32.CreateToolhelp32Snapshot(2, 0)
    entry, parents = PROCESSENTRY32(dwSize=C.sizeof(PROCESSENTRY32)), {}
    ok = k32.Process32FirstW(snap, C.byref(entry))
    while ok:
        parents[entry.th32ProcessID] = entry.th32ParentProcessID
        ok = k32.Process32NextW(snap, C.byref(entry))
    k32.CloseHandle(snap)
    tree, grew = {root}, True
    while grew:
        more = {p for p, q in parents.items() if q in tree} - tree
        tree |= more
        grew = bool(more)
    return tree


def memory(app):
    pids = app.pids()
    private_ws = private = 0
    for pid in pids:
        h = check(k32.OpenProcess(0x1000, False, pid))
        m = MEM_EX2(cb=C.sizeof(MEM_EX2))
        ok = psapi.GetProcessMemoryInfo(h, C.byref(m), C.sizeof(m))
        k32.CloseHandle(h)
        check(ok)
        private_ws += m.PrivateWorkingSetSize
        private += m.PrivateUsage
    return {"private_working_set": private_ws, "private_bytes": private,
            "processes": len(pids), "same_as_pid_tree": set(pids) == descendants(app.pid)}


def prepare(work):
    folder = os.path.join(work, "folder")
    files = [os.path.join(folder, "bench-%s.txt" % n) for n in ("one", "two", "three")]
    if not os.path.isdir(folder):
        os.makedirs(folder)
        for name in files:
            with open(name, "w", newline="\n") as f:
                for i in range(1, 1001):
                    f.write("%04d The quick brown fox jumps over the lazy dog while seven "
                            "wizards mix a jug of bad liquor, and nobody minds.\n" % i)
    user = os.path.join(work, "vscode-user")
    if not os.path.isdir(user):
        os.makedirs(os.path.join(user, "User"))
        os.makedirs(os.path.join(work, "vscode-ext"))
        with open(os.path.join(user, "User", "settings.json"), "w") as f:
            json.dump({"workbench.startupEditor": "none"}, f)
    return folder, files


def folder_size(path, skip=()):
    total = count = 0
    for base, dirs, names in os.walk(path):
        if base == path:
            dirs[:] = [d for d in dirs if d not in skip]
        for n in names:
            total += os.path.getsize(os.path.join(base, n))
            count += 1
    return {"bytes": total, "files": count}


def summary(values):
    return {"median": statistics.median(values), "min": min(values), "max": max(values)}


def main():
    ap = argparse.ArgumentParser()
    for name in ("work", "bloody", "code", "phase"):
        ap.add_argument("--" + name, required=True)
    a = ap.parse_args()
    out = os.path.join(a.work, "results")
    os.makedirs(out, exist_ok=True)

    if a.phase == "size":
        print(json.dumps({
            "Bloody Code": folder_size(os.path.dirname(a.bloody), skip=("data",)),
            "VS Code": folder_size(os.path.dirname(a.code))}, indent=1))
        return

    folder, files = prepare(a.work)
    # VS Code's built-in Copilot would write its logs to the user's own folder.
    os.environ["COPILOT_HOME"] = os.path.join(a.work, "copilot")
    commands = {
        "Bloody Code": [a.bloody, folder] + files,
        "VS Code": [a.code,
                    "--user-data-dir=" + os.path.join(a.work, "vscode-user"),
                    "--extensions-dir=" + os.path.join(a.work, "vscode-ext"),
                    "--shared-data-dir=" + os.path.join(a.work, "vscode-shared"),
                    "--disable-workspace-trust", "--skip-welcome", "--skip-release-notes",
                    "--disable-updates", "--disable-telemetry", folder] + files}

    u32.SetProcessDpiAwarenessContext(C.c_void_p(-4))
    desk = check(u32.CreateDesktopW(DESKTOP, None, None, 0, 0x10000000, None))
    check(u32.SetThreadDesktop(desk))

    rounds = {"probe": 1, "start": 10, "memory": 5}[a.phase]
    results = {name: [] for name in commands}
    # Round 0 is the warm-up and is not counted. Who goes first changes every round.
    # Memory needs none when it is measured after the start times.
    for n in range(1 if a.phase == "memory" else 0, rounds + 1):
        order = list(commands) if n % 2 == 0 else list(commands)[::-1]
        for name in order:
            app = App(desk, commands[name], folder)
            shot = None
            try:
                if a.phase == "memory":
                    # No capture before the measurement, so that it cannot add memory.
                    time.sleep(max(0, app.t0 + IDLE_SECONDS - time.perf_counter()))
                    row = memory(app)
                    hit, shot = wait_for_text(app)
                    row["text_shown"] = shot is not None
                else:
                    row, shot = wait_for_text(app)
                if a.phase == "probe":
                    time.sleep(8)
                    for i, (hwnd, w, h) in enumerate(app.windows()):
                        late = Shot(hwnd, w, h)
                        row["lines_8s_later"] = late.text_lines()
                        late.png(os.path.join(out, "probe-%s-%d-late%d.png" % (name[:2], n, i)))
            finally:
                closed = app.close()
            row["closed_by_itself"] = closed
            if shot:
                shot.png(os.path.join(out, "%s-%s-%02d.png" % (a.phase, name[:2], n)))
            print(n, name, json.dumps(row), flush=True)
            if n:
                results[name].append(row)
            time.sleep(PAUSE)

    keys = {"probe": [], "start": ["text_ms", "window_ms"],
            "memory": ["private_working_set", "private_bytes", "processes"]}[a.phase]
    report = {name: {k: summary([r[k] for r in rows]) for k in keys
                     if all(r.get(k) is not None for r in rows)}
              for name, rows in results.items()}
    with open(os.path.join(out, a.phase + ".json"), "w") as f:
        json.dump({"rows": results, "summary": report}, f, indent=1)
    print(json.dumps(report, indent=1))


if __name__ == "__main__":
    main()
