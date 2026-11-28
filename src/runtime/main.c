/*
 * X-COM recomp - host, built once per lifted program (XCOM_PROG: geoscape,
 * tactical, intro).
 *
 * The program's lifted code runs on pcrecomp's DOS/4GW host (runtime/dos32),
 * which answers DOS, DPMI, the BIOS, the VGA, the timer, the keyboard and the
 * mouse. This file is the window around it (pcrecomp's presenter,
 * runtime/present: F12 scaling, F11 fullscreen, F9 color, F10 settings, the
 * pad, xcom.ini for both programs), the frame dos32 composes, the keyboard and
 * mouse into it, and the switches test runs use.
 *
 * The geoscape host also plays GO.COM's part: it runs GEOSCAPE.EXE "0", and
 * while that exits with 2 it runs tactical.exe beside it (MISSDAT/ carries
 * the mission over) and then GEOSCAPE.EXE "1" again.
 *
 * The game runs in a data folder (default `data`), a copy of `game` made on
 * the first run, so saves and MISSDAT/ never touch your copy of the game.
 *
 * Its sound is its own code driving a Sound Blaster (its effects) and the
 * AdLib's FM chip (its music): pcrecomp's sb.c puts one on the bus at 220h,
 * IRQ 7, DMA 1, as SOUND.CFG names, and the mixer plays it. --mute (or
 * PCRECOMP_MUTE=1) opens no sound device, and --wav FILE then writes the mix.
 * A headless run has no card unless --wav asks for the sound, and --nosound
 * takes it off the bus in a window too: with the card there, start-up takes
 * longer, and the manual check asks a page the scripted runs can't foresee.
 *
 *   geoscape [--game DIR] [--data DIR] [--args A] [--headless] [--seconds S]
 *            [--shot S FILE]... [--keys "S:key,..."] [--tkeys ..] [--tshot S FILE] [--log]
 *            [--mute] [--wav FILE] [--nosound]
 *            [--scale MODE] [--look natural|vivid] [--fullscreen] [--windowed] [--gdi] [--no-pad]
 *
 * --keys presses a key at S seconds of guest time: enter space esc up down
 * left right ctrl alt shift tab y n f1..f10, 1..9, a..z; key+S holds it S seconds.
 * click@X;Y clicks, rclick@X;Y right-clicks and move@X;Y moves the mouse, in
 * 320x200 screen pixels.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dos32.h"
#include "audio.h"
#include "sb.h"
#include "present/present.h"

extern const uint32_t recomp_image_base, recomp_image_size, recomp_image_stack, recomp_entry_va;
extern const uint8_t recomp_image[];
extern const dos32_module recomp_modules[];
extern const int recomp_module_count;

static dos32_config cfg;
static int headless;
static double seconds;
static volatile LONG exit_code;

/* ---- test runs ------------------------------------------------------------ */

typedef struct { double at; char what[MAX_PATH]; } due_t;
static due_t shots[16], keys[1024];
static int nshots, nkeys, ishot, ikey, held_key, mouse_x, mouse_y;   /* held_key -1: the mouse button */
static double release_at;
static uint32_t frame[1280 * 1024];

static int key_code(const char* k) {
    static const struct { const char* n; int sc; } t[] = {
        {"enter",0x1C},{"space",0x39},{"esc",0x01},{"up",0xE048},{"down",0xE050},
        {"left",0xE04B},{"right",0xE04D},{"ctrl",0x1D},{"alt",0x38},{"shift",0x2A},
        {"tab",0x0F},{"y",0x15},{"n",0x31},{"f1",0x3B},{"f2",0x3C},{"f3",0x3D},{"f4",0x3E},
        {"f5",0x3F},{"f6",0x40},{"f7",0x41},{"f8",0x42},{"f9",0x43},{"f10",0x44}};
    for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) if (!_stricmp(k, t[i].n)) return t[i].sc;
    if (k[0] == '0' && k[1] == 'x') return (int)strtol(k, NULL, 16);   /* a raw scancode */
    if (k[0] >= '1' && k[0] <= '9' && !k[1]) return 0x02 + (k[0] - '1');
    if (k[0] == '0' && !k[1]) return 0x0B;
    if (k[0] && !k[1]) {
        static const char row[] = "qwertyuiop\0\0\0\0asdfghjkl\0\0\0\0\0zxcvbnm";
        const char* p = memchr(row, k[0] | 0x20, sizeof row);
        if (p) return 0x10 + (int)(p - row);
    }
    return 0;
}

static void write_bmp(const char* path) {
    int w, h;
    if (!dos32_frame(frame, 1280, 1024, &w, &h)) { printf("[shot] no graphics mode yet (mode %02X)\n", dos32_video_mode()); return; }
    FILE* f = fopen(path, "wb");
    if (!f) return;
    uint32_t stride = ((uint32_t)w * 3 + 3) & ~3u, size = stride * h;
    BITMAPINFOHEADER bh = { sizeof bh, w, h, 1, 24, BI_RGB };
    BITMAPFILEHEADER fh = { 0x4D42, sizeof fh + sizeof bh + size, 0, 0, sizeof fh + sizeof bh };
    fwrite(&fh, sizeof fh, 1, f);
    fwrite(&bh, sizeof bh, 1, f);
    uint8_t* row = calloc(1, stride);
    for (int y = h - 1; y >= 0; y--) {
        for (int x = 0; x < w; x++) {
            uint32_t p = frame[y * w + x];
            row[x * 3] = (uint8_t)p; row[x * 3 + 1] = (uint8_t)(p >> 8); row[x * 3 + 2] = (uint8_t)(p >> 16);
        }
        fwrite(row, stride, 1, f);
    }
    free(row);
    fclose(f);
    printf("[shot] %dx%d mode %02X -> %s\n", w, h, dos32_video_mode(), path);
}

/* At every retrace: what is due. */
static LARGE_INTEGER qpf, qp0;
static double now_s(void) {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (double)(t.QuadPart - qp0.QuadPart) / qpf.QuadPart;
}

/* --mailbox FILE: lines dropped into FILE while the game runs are done at
 * once, 0.4 s apart: a key or mouse action as in --keys, `shot PATH`,
 * `pace S` (seconds per keyboard poll, see dos32_kbhit_idle), `peek ADDR N`
 * (N guest dwords from ADDR, hex), `where`
 * (the lifted function running and the code addresses on the guest stack)
 * or `quit`. The file is deleted when read. Drives a headless run step by step. */
static char mailbox[MAX_PATH];
static void read_mailbox(double t) {
    FILE* f = fopen(mailbox, "r");
    if (!f) return;
    char line[MAX_PATH];
    double at = t;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!strncmp(line, "shot ", 5)) write_bmp(line + 5);
        else if (!strcmp(line, "quit")) dos32_quit = 1;
        else if (!strncmp(line, "pace ", 5)) dos32_kbhit_idle = atof(line + 5);
        else if (!strncmp(line, "peek ", 5)) {   /* peek ADDR N: N guest dwords (Syndicate's) */
            unsigned a = 0, n = 1;
            sscanf(line + 5, "%x %u", &a, &n);
            printf("[peek] %08X:", a);
            for (unsigned k = 0; k < n && k < 256; k++) printf(" %08X", *(uint32_t*)dos32_mem(a + 4 * k));
            printf("\n");
        }
        else if (!strcmp(line, "where")) {   /* the lifted function running, and code addresses on the stack */
            extern uint32_t g_cur_func, g_esp;
            printf("[where] in 0x%08X, esp 0x%08X:", g_cur_func, g_esp);
            for (int k = 0; k < 64; k++) {
                uint32_t v = *(uint32_t*)dos32_mem(g_esp + 4 * k);
                if (v >= recomp_image_base && v < recomp_image_base + 0x50000) printf(" %08X", v);
            }
            printf("\n");
        }
        else if (line[0] && nkeys < 1024) {
            keys[nkeys].at = at;
            strcpy(keys[nkeys++].what, line);
            at += 0.4;
        }
    }
    fclose(f);
    remove(mailbox);
}

static void on_retrace(void) {
    double t = now_s();
    static int tick;
    if (mailbox[0] && ++tick % 14 == 0) read_mailbox(t);
    while (ishot < nshots && t >= shots[ishot].at) write_bmp(shots[ishot++].what);
    if (held_key && t >= release_at) {
        if (held_key < 0) dos32_mouse(mouse_x, mouse_y, 0); else dos32_key(held_key, 0);
        held_key = 0;
    }
    while (!held_key && ikey < nkeys && t >= keys[ikey].at) {
        char* hold = strchr(keys[ikey].what, '+');   /* key+S: hold it S seconds */
        double dur = hold ? (*hold = 0, atof(hold + 1)) : 0.15;
        int mx, my;
        const char* w = keys[ikey].what;
        if (sscanf(w, "click@%d;%d", &mx, &my) == 2 || sscanf(w, "rclick@%d;%d", &mx, &my) == 2 ||
            sscanf(w, "move@%d;%d", &mx, &my) == 2) {
            int click = w[0] == 'c' ? 1 : w[0] == 'r' ? 2 : 0;   /* screen pixels of the 320x200 frame */
            printf("[keys] %.1fs %s\n", t, keys[ikey].what);
            ikey++;
            dos32_mouse(mx, my, click);
            if (click) { held_key = -1; release_at = t + dur; mouse_x = mx; mouse_y = my; }
            continue;
        }
        int sc = key_code(keys[ikey].what);
        printf("[keys] %.1fs %s\n", t, keys[ikey].what);
        ikey++;
        if (sc) { dos32_key(sc, 1); held_key = sc; release_at = t + dur; }
    }
    if (seconds > 0 && t >= seconds) { printf("[xcom] %.0f s: done\n", seconds); dos32_quit = 1; }
}

static int parse_due(const char* s, due_t* d, int n, int max) {
    while (s && *s && n < max) {
        char* end;
        d[n].at = strtod(s, &end);
        if (*end != ':') break;
        s = end + 1;
        int k = 0;
        while (*s && *s != ',' && k < MAX_PATH - 1) d[n].what[k++] = *s++;
        d[n].what[k] = 0;
        n++;
        if (*s == ',') s++;
    }
    return n;
}

/* ---- the window: pcrecomp's presenter --------------------------------------- */

static uint32_t* shown;          /* dos32's screen through the palette, on the heap */
static int shown_w = 320, shown_h = 200;

static int xcom_frame(present_frame* f) {
    int w, h;
    if (!shown && !(shown = calloc(1280 * 1024, 4))) return 0;
    if (dos32_frame(shown, 1280, 1024, &w, &h)) { shown_w = w; shown_h = h; }
    memset(f, 0, sizeof *f);
    f->px = shown; f->w = shown_w; f->h = shown_h; f->bpp = 32;
    f->aspect_w = 4; f->aspect_h = 3;   /* 320x200 on a 4:3 monitor: its pixels were tall */
    return 1;
}

/* The pad (pcrecomp's mapper, controller.ini beside the exe): the game is played
 * with the mouse, so the left stick is the pointer and A and B its buttons. */
#define PAD_KEYS "; X-COM's Xbox controller (pcrecomp's mapper)\r\npointer = left_stick\r\na = MOUSE1\r\nb = MOUSE2\r\n"

static void xcom_mute(int on) { audio_master(on ? 0 : 127); }

present_hooks present_title = {
    .name = "X-COM: UFO Defense",     /* main() names the Battlescape's */
    .ini = "xcom.ini",
    .section = "display",
    .frame = xcom_frame,
    .key = dos32_key,
    .mouse = dos32_mouse,
    .mute = xcom_mute,
};

static const char* prog_args = NULL;

static const char* dos_path(void) {
    return !strcmp(XCOM_PROG, "geoscape") ? "C:\\UFOEXE\\GEOSCAPE.EXE"
         : !strcmp(XCOM_PROG, "tactical") ? "C:\\UFO2EXE\\TACTICAL.EXE" : "C:\\INTRO.EXE";
}

/* GO.COM: geoscape "0"; while it exits with 2 (a mission is set up in
 * MISSDAT/): tactical "1", then geoscape "1". 0 is Quit to DOS.
 * The tactical host gets the same switches, with --tkeys/--tshot as its
 * --keys/--shot. */
static int chain_argc;
static char** chain_argv;
static int run_tactical(void) {
    char exe[MAX_PATH], cmd[4096];
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    char* sl = strrchr(exe, '\\');
    strcpy(sl ? sl + 1 : exe, "tactical.exe");
    snprintf(cmd, sizeof cmd, "\"%s\"", exe);
    for (int i = 1; i < chain_argc; i++) {
        const char* a = chain_argv[i];
        size_t n = strlen(cmd);
        if (!strcmp(a, "--args") || !strcmp(a, "--keys") || !strcmp(a, "--wav")) { i++; continue; }
        if (!strcmp(a, "--shot")) { i += 2; continue; }
        if (!strcmp(a, "--tkeys") && i + 1 < chain_argc) { snprintf(cmd + n, sizeof cmd - n, " --keys \"%s\"", chain_argv[++i]); continue; }
        if (!strcmp(a, "--tshot") && i + 2 < chain_argc) {
            snprintf(cmd + n, sizeof cmd - n, " --shot %s \"%s\"", chain_argv[i + 1], chain_argv[i + 2]);
            i += 2; continue;
        }
        snprintf(cmd + n, sizeof cmd - n, strchr(a, ' ') ? " \"%s\"" : " %s", a);
    }
    STARTUPINFOA si = { sizeof si };
    PROCESS_INFORMATION pi;
    printf("[xcom] -> %s\n", cmd);
    if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) { printf("[xcom] no tactical.exe\n"); return 2; }
    if (present_window()) ShowWindowAsync((HWND)present_window(), SW_HIDE);   /* the Battlescape's window instead */
    WaitForSingleObject(pi.hProcess, INFINITE);
    if (present_window()) ShowWindowAsync((HWND)present_window(), SW_SHOW);
    DWORD rc = 0;
    GetExitCodeProcess(pi.hProcess, &rc);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    printf("[xcom] tactical exited (%lu)\n", rc);
    return (int)rc;
}

static DWORD WINAPI game_thread(LPVOID p) {
    (void)p;
    cfg.args = prog_args ? prog_args : !strcmp(XCOM_PROG, "tactical") ? "\"1\"" : "\"0\"";
    exit_code = dos32_run(&cfg);
    printf("[xcom] %s exited (%ld)\n", XCOM_PROG, exit_code);
    if (!strcmp(XCOM_PROG, "geoscape") && !prog_args)
        while (exit_code == 2 && !dos32_quit) {
            run_tactical();
            if (dos32_quit) break;
            cfg.args = "\"1\"";
            exit_code = dos32_run(&cfg);
            printf("[xcom] geoscape exited (%ld)\n", exit_code);
        }
    if (!headless) present_close();
    return 0;
}

/* The data folder: a copy of the game, made the first time. */
static void copy_tree(const char* from, const char* to) {
    char pat[MAX_PATH], a[MAX_PATH], b[MAX_PATH];
    WIN32_FIND_DATAA fd;
    CreateDirectoryA(to, NULL);
    snprintf(pat, MAX_PATH, "%s\\*", from);
    HANDLE f = FindFirstFileA(pat, &fd);
    if (f == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.cFileName[0] == '.') continue;
        snprintf(a, MAX_PATH, "%s\\%s", from, fd.cFileName);
        snprintf(b, MAX_PATH, "%s\\%s", to, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) copy_tree(a, b);
        else CopyFileA(a, b, TRUE);
    } while (FindNextFileA(f, &fd));
    FindClose(f);
}

int main(int argc, char** argv) {
    const char* game = "game";
    const char* data = "data";
    const char* wav = NULL;
    int mute = getenv("PCRECOMP_MUTE") && atoi(getenv("PCRECOMP_MUTE")), nosound = 0;
    chain_argc = argc;
    chain_argv = argv;
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);   /* the presenter's lines, in order, in a redirected log */
    present_load_settings();             /* xcom.ini; the options below override it */
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--headless")) headless = 1;
        else if (present_arg(argc, argv, &i)) {}   /* --scale, --fullscreen, --gdi... */
        else if (!strcmp(argv[i], "--log")) cfg.log = 1;
        else if (!strcmp(argv[i], "--mute")) mute = 1;
        else if (!strcmp(argv[i], "--nosound")) nosound = 1;
        else if (!strcmp(argv[i], "--wav") && i + 1 < argc) wav = argv[++i];
        else if (!strcmp(argv[i], "--game") && i + 1 < argc) game = argv[++i];
        else if (!strcmp(argv[i], "--data") && i + 1 < argc) data = argv[++i];
        else if (!strcmp(argv[i], "--args") && i + 1 < argc) prog_args = argv[++i];
        else if (!strcmp(argv[i], "--seconds") && i + 1 < argc) seconds = atof(argv[++i]);
        else if (!strcmp(argv[i], "--shot") && i + 2 < argc && nshots < 16) {
            shots[nshots].at = atof(argv[++i]);
            GetFullPathNameA(argv[++i], MAX_PATH, shots[nshots++].what, NULL);
        } else if (!strcmp(argv[i], "--keys") && i + 1 < argc) nkeys = parse_due(argv[++i], keys, nkeys, 1024);
        else if (!strcmp(argv[i], "--mailbox") && i + 1 < argc) GetFullPathNameA(argv[++i], MAX_PATH, mailbox, NULL);
        else if (!strcmp(argv[i], "--tkeys") && i + 1 < argc) i++;
        else if (!strcmp(argv[i], "--tshot") && i + 2 < argc) i += 2;
        else {
            printf("usage: %s [--game DIR] [--data DIR] [--args A] [--headless] [--seconds S] [--shot S FILE]\n"
                   "       [--keys \"S:key,...\"] [--tkeys \"S:key,...\"] [--tshot S FILE] [--log] [--mute] [--wav FILE] [--nosound]\n"
                   "       [--scale MODE] [--look natural|vivid] [--fullscreen] [--windowed] [--gdi] [--no-pad]\n", XCOM_PROG);
            return 1;
        }
    }
    static char root[MAX_PATH], src[MAX_PATH], probe[MAX_PATH];
    GetFullPathNameA(data, MAX_PATH, root, NULL);
    GetFullPathNameA(game, MAX_PATH, src, NULL);
    snprintf(probe, MAX_PATH, "%s\\GEODATA", root);
    if (GetFileAttributesA(probe) == INVALID_FILE_ATTRIBUTES) {
        printf("X-COM recomp: making the data folder %s from %s\n", root, src);
        copy_tree(src, root);
    }
    cfg.root = root;
    cfg.cwd = "\\";
    cfg.progname = dos_path();
    cfg.image = recomp_image;
    cfg.image_base = recomp_image_base;
    cfg.image_size = recomp_image_size;
    cfg.entry = recomp_entry_va;
    cfg.stack = recomp_image_stack;
    cfg.modules = recomp_modules;
    cfg.module_count = recomp_module_count;
    QueryPerformanceFrequency(&qpf);
    QueryPerformanceCounter(&qp0);
    dos32_on_retrace = on_retrace;
    /* The Geoscape advances game time between keyboard polls, as fast as the
     * CPU let it: ~20 ms a poll puts "5 Secs" near a 486's pace. XCOM_PACE
     * overrides it (seconds per poll). */
    dos32_kbhit_idle = getenv("XCOM_PACE") ? atof(getenv("XCOM_PACE")) : !strcmp(XCOM_PROG, "geoscape") ? 0.02 : 0;
    printf("X-COM recomp (%s): %s as C:\\\n", XCOM_PROG, root);

    audio_init(headless || mute);        /* a sound device unless headless or muted */
    audio_pump(wav);                     /* without one, the mix at the clock's pace (and --wav) */
    if (!nosound && (!headless || wav)) sb_init(0x220, 7, 1);   /* SOUND.CFG's card */

    HANDLE t = CreateThread(NULL, 256u << 20, game_thread, NULL, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    if (headless) { WaitForSingleObject(t, INFINITE); return (int)exit_code; }
    if (!strcmp(XCOM_PROG, "tactical")) present_title.name = "X-COM: Battlescape";
    present_pad_keys(PAD_KEYS);
    present_run();                       /* until the window closes, or the game ends */
    dos32_quit = 1;
    WaitForSingleObject(t, 5000);
    return (int)exit_code;
}
