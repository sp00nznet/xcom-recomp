"""livecheck.py - check that live window input reaches the game.

Starts build/geoscape.exe in its window, on a private desktop of its own (a
unique name, invisible: nothing shows on the real screens), posts real mouse
and keyboard messages to that window - the ones Windows sends when you click
and type - and has the game save its own framebuffer through the mailbox
(--mailbox `shot`). The window path is the one a player uses: WM_LBUTTONDOWN
and WM_KEYDOWN through the window procedure, not the --keys script.

    py -3 tools/livecheck.py [--data work/live] [--out work/live]

Clicks English, types the manual code for page 37 (DOS32_EPOCH pinned, see
tools/keys.sh), and passes if the main menu comes up. Writes <out>_lang.png
and <out>_menu.png. The process is killed by its PID at the end.
"""
import argparse, ctypes, ctypes.wintypes as W, os, shutil, subprocess, sys, time, uuid
from PIL import Image

u32, k32 = ctypes.windll.user32, ctypes.windll.kernel32
u32.CreateDesktopW.restype = W.HANDLE
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


class STARTUPINFO(ctypes.Structure):
    _fields_ = [('cb', W.DWORD), ('lpReserved', W.LPWSTR), ('lpDesktop', W.LPWSTR), ('lpTitle', W.LPWSTR),
                ('x', W.DWORD), ('y', W.DWORD), ('cx', W.DWORD), ('cy', W.DWORD), ('cxc', W.DWORD),
                ('cyc', W.DWORD), ('fill', W.DWORD), ('dwFlags', W.DWORD), ('wShow', W.WORD),
                ('cb2', W.WORD), ('r2', ctypes.c_void_p), ('hIn', W.HANDLE), ('hOut', W.HANDLE), ('hErr', W.HANDLE)]


class PI(ctypes.Structure):
    _fields_ = [('hProcess', W.HANDLE), ('hThread', W.HANDLE), ('pid', W.DWORD), ('tid', W.DWORD)]


def window_of(pid, desk):
    found = []
    cb = ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def f(h, _):
        p = W.DWORD(); u32.GetWindowThreadProcessId(h, ctypes.byref(p))
        if p.value == pid and u32.IsWindowVisible(h):
            found.append(h)
        return True
    u32.EnumDesktopWindows(W.HANDLE(desk), cb(f), 0)
    return found[0] if found else None


def shot(mailbox, path):
    open(mailbox + '.tmp', 'w').write('shot %s\n' % path)
    os.replace(mailbox + '.tmp', mailbox)
    for _ in range(100):
        if not os.path.exists(mailbox) and os.path.exists(path):
            time.sleep(0.5)
            return Image.open(path).convert('RGB')
        time.sleep(0.2)
    sys.exit('livecheck: no shot (is the game running?)')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--data', default=os.path.join(ROOT, 'work', 'live'))
    ap.add_argument('--out', default=os.path.join(ROOT, 'work', 'live'))
    a = ap.parse_args()
    shutil.rmtree(a.data, ignore_errors=True)
    mailbox = os.path.abspath(a.out + '_mb.txt')
    if os.path.exists(mailbox):
        os.remove(mailbox)
    desk_name = 'xcomlive-' + uuid.uuid4().hex[:12]
    desk = u32.CreateDesktopW(desk_name, None, None, 0, 0x10000000, None)   # GENERIC_ALL
    if not desk:
        sys.exit('livecheck: CreateDesktop failed')
    si = STARTUPINFO(); si.cb = ctypes.sizeof(si); si.lpDesktop = desk_name
    pi = PI()
    env = dict(os.environ, DOS32_EPOCH='788918400')
    envb = ctypes.create_unicode_buffer(''.join('%s=%s\0' % kv for kv in env.items()) + '\0')
    cmd = '"%s" --data "%s" --mailbox "%s" --nosound' % (os.path.join(ROOT, 'build', 'geoscape.exe'), a.data, mailbox)
    log = open(a.out + '.log', 'w')
    if not k32.CreateProcessW(None, ctypes.create_unicode_buffer(cmd), None, None, False,
                              0x00000400 | 0x08000000, envb, ROOT, ctypes.byref(si), ctypes.byref(pi)):
        sys.exit('livecheck: CreateProcess failed')   # CREATE_UNICODE_ENVIRONMENT | CREATE_NO_WINDOW
    print('[live] pid %d on desktop %s' % (pi.pid, desk_name))
    ok = False
    try:
        h = None
        for _ in range(100):
            h = window_of(pi.pid, desk)
            if h:
                break
            time.sleep(0.2)
        if not h:
            sys.exit('livecheck: no window')
        r = W.RECT(); u32.GetClientRect(h, ctypes.byref(r))
        sx, sy = r.right / 320.0, r.bottom / 200.0

        def click(x, y):
            lp = int(y * sy) << 16 | int(x * sx)
            u32.PostMessageW(h, 0x0200, 0, lp)            # WM_MOUSEMOVE
            time.sleep(0.2)
            u32.PostMessageW(h, 0x0201, 1, lp)            # WM_LBUTTONDOWN, MK_LBUTTON
            time.sleep(0.2)
            u32.PostMessageW(h, 0x0202, 0, lp)            # WM_LBUTTONUP

        def key(vk):
            sc = u32.MapVirtualKeyW(vk, 0)
            u32.PostMessageW(h, 0x0100, vk, 1 | sc << 16)               # WM_KEYDOWN
            time.sleep(0.15)
            u32.PostMessageW(h, 0x0101, vk, 1 | sc << 16 | 0xC0000000)  # WM_KEYUP
            time.sleep(0.25)

        time.sleep(30)                                     # to the language screen
        shot(mailbox, os.path.abspath(a.out + '_lang.bmp')).resize((640, 400)).save(a.out + '_lang.png')
        click(160, 100)                                    # ENGLISH
        time.sleep(10)
        sys.path.insert(0, ROOT)
        import run_lift
        for c in run_lift.manual_code(37):                 # the manual's code for page 37, from your copy
            key(ord(c))
        key(0x0D)
        time.sleep(15)
        im = shot(mailbox, os.path.abspath(a.out + '_menu.bmp'))
        im.resize((640, 400)).save(a.out + '_menu.png')
        # The main menu's three buttons share one colour at their centres.
        px = [im.getpixel((100, y)) for y in (100, 128, 156)]
        ok = px[0] == px[1] == px[2] and px[0] != (0, 0, 0)
    finally:
        k32.TerminateProcess(pi.hProcess, 1)               # by its handle: this PID only
        k32.WaitForSingleObject(pi.hProcess, 5000)
        u32.CloseDesktop(W.HANDLE(desk))
    print('[live] %s: %s' % ('PASS' if ok else 'FAIL', a.out + '_menu.png'))
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
