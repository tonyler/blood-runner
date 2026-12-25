#include <dlfcn.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef unsigned long XID;
typedef XID Window;
typedef XID Drawable;
typedef void Display;
typedef void Visual;
typedef void *GC;

typedef struct {
    int width, height, xoffset, format;
    char *data;
    int byte_order, bitmap_unit, bitmap_bit_order, bitmap_pad, depth, bytes_per_line, bits_per_pixel;
    unsigned long red_mask, green_mask, blue_mask;
    char *obdata;
    struct {
        void *(*create_image)(void);
        int (*destroy_image)(void *);
        unsigned long (*get_pixel)(void *, int, int);
        int (*put_pixel)(void *, int, int, unsigned long);
        void *(*sub_image)(void *, int, int, unsigned int, unsigned int);
        int (*add_pixel)(void *, long);
    } f;
} XImage;

typedef struct {
    int type;
    unsigned long serial;
    int send_event;
    Display *display;
    Window window, root, subwindow;
    unsigned long time;
    int x, y, x_root, y_root;
    unsigned int state, keycode;
    int same_screen;
} XKeyEvent;

typedef union { int type; XKeyEvent xkey; long pad[24]; } XEvent;

#define KeyPress 2
#define KeyRelease 3
#define ClientMessage 33
#define KeyPressMask (1L << 0)
#define KeyReleaseMask (1L << 1)
#define ExposureMask (1L << 15)
#define ZPixmap 2

static void *x11_lib = NULL;
static Display *dpy = NULL;
static Window win = 0;
static GC gc = NULL;
static XImage *ximg = NULL;
static uint32_t *bgra_buf = NULL;
static uint32_t key_mask = 0;

static Display *(*pXOpenDisplay)(const char *);
static int (*pXDefaultScreen)(Display *);
static Window (*pXRootWindow)(Display *, int);
static Visual *(*pXDefaultVisual)(Display *, int);
static int (*pXDefaultDepth)(Display *, int);
static Window (*pXCreateSimpleWindow)(Display *, Window, int, int, unsigned int, unsigned int, unsigned int, unsigned long, unsigned long);
static int (*pXSelectInput)(Display *, Window, long);
static int (*pXMapWindow)(Display *, Window);
static int (*pXStoreName)(Display *, Window, const char *);
static GC (*pXCreateGC)(Display *, Drawable, unsigned long, void *);
static XImage *(*pXCreateImage)(Display *, Visual *, unsigned int, int, int, char *, unsigned int, unsigned int, int, int);
static int (*pXPutImage)(Display *, Drawable, GC, XImage *, int, int, int, int, unsigned int, unsigned int);
static int (*pXFlush)(Display *);
static int (*pXPending)(Display *);
static int (*pXNextEvent)(Display *, XEvent *);
static unsigned long (*pXLookupKeysym)(XKeyEvent *, int);
static int (*pXCloseDisplay)(Display *);

int32_t br_init(int32_t w, int32_t h, int32_t headless) {
    key_mask = 0;
    if (headless) return 0;
    const char *disp = getenv("DISPLAY");
    if (!disp || !disp[0]) return 0;
    x11_lib = dlopen("libX11.so.6", RTLD_LAZY);
    if (!x11_lib) return 0;
    pXOpenDisplay = dlsym(x11_lib, "XOpenDisplay");
    pXDefaultScreen = dlsym(x11_lib, "XDefaultScreen");
    pXRootWindow = dlsym(x11_lib, "XRootWindow");
    pXDefaultVisual = dlsym(x11_lib, "XDefaultVisual");
    pXDefaultDepth = dlsym(x11_lib, "XDefaultDepth");
    pXCreateSimpleWindow = dlsym(x11_lib, "XCreateSimpleWindow");
    pXSelectInput = dlsym(x11_lib, "XSelectInput");
    pXMapWindow = dlsym(x11_lib, "XMapWindow");
    pXStoreName = dlsym(x11_lib, "XStoreName");
    pXCreateGC = dlsym(x11_lib, "XCreateGC");
    pXCreateImage = dlsym(x11_lib, "XCreateImage");
    pXPutImage = dlsym(x11_lib, "XPutImage");
    pXFlush = dlsym(x11_lib, "XFlush");
    pXPending = dlsym(x11_lib, "XPending");
    pXNextEvent = dlsym(x11_lib, "XNextEvent");
    pXLookupKeysym = dlsym(x11_lib, "XLookupKeysym");
    pXCloseDisplay = dlsym(x11_lib, "XCloseDisplay");
    if (!pXOpenDisplay || !pXCreateSimpleWindow || !pXCreateImage || !pXPutImage) return 0;
    dpy = pXOpenDisplay(NULL);
    if (!dpy) return 0;
    int scr = pXDefaultScreen(dpy);
    win = pXCreateSimpleWindow(dpy, pXRootWindow(dpy, scr), 40, 40, (unsigned int)w, (unsigned int)h, 0, 0, 0);
    pXStoreName(dpy, win, "Blood Runner - 3D City-Block Traversal (Blood-lang)");
    pXSelectInput(dpy, win, KeyPressMask | KeyReleaseMask | ExposureMask);
    pXMapWindow(dpy, win);
    gc = pXCreateGC(dpy, win, 0, NULL);
    bgra_buf = (uint32_t *)calloc((size_t)w * (size_t)h, sizeof(uint32_t));
    ximg = pXCreateImage(dpy, pXDefaultVisual(dpy, scr), (unsigned int)pXDefaultDepth(dpy, scr), ZPixmap, 0, (char *)bgra_buf, (unsigned int)w, (unsigned int)h, 32, 0);
    pXFlush(dpy);
    return 1;
}

static uint32_t keysym_bit(unsigned long ks) {
    switch (ks) {
        case 'w': case 'W': case 0xff52: return 1u << 0;
        case 's': case 'S': case 0xff54: return 1u << 1;
        case 'a': case 'A': case 0xff51: return 1u << 2;
        case 'd': case 'D': case 0xff53: return 1u << 3;
        case ' ': return 1u << 4;
        case 0xffe1: case 0xffe2: case 'e': case 'E': return 1u << 5;
        case 0xff1b: case 'q': case 'Q': return 1u << 6;
        default: return 0;
    }
}

uint32_t br_poll(void) {
    if (!dpy) return 0;
    while (pXPending(dpy) > 0) {
        XEvent ev;
        pXNextEvent(dpy, &ev);
        if (ev.type == KeyPress) key_mask |= keysym_bit(pXLookupKeysym(&ev.xkey, 0));
        else if (ev.type == KeyRelease) key_mask &= ~keysym_bit(pXLookupKeysym(&ev.xkey, 0));
        else if (ev.type == ClientMessage) key_mask |= (1u << 6);
    }
    return key_mask;
}

void br_present(const uint8_t *rgba, size_t len, int32_t w, int32_t h) {
    if (!dpy || !ximg || !bgra_buf) return;
    int n = w * h;
    if ((size_t)(n * 4) > len) return;
    for (int i = 0; i < n; i++) {
        bgra_buf[i] = ((uint32_t)rgba[i * 4] << 16) | ((uint32_t)rgba[i * 4 + 1] << 8) | (uint32_t)rgba[i * 4 + 2];
    }
    pXPutImage(dpy, win, gc, ximg, 0, 0, 0, 0, (unsigned int)w, (unsigned int)h);
    pXFlush(dpy);
}

void br_sleep_ms(int32_t ms) { if (ms > 0) usleep((useconds_t)ms * 1000u); }

void br_shutdown(void) {
    if (dpy) { pXCloseDisplay(dpy); dpy = NULL; }
    if (bgra_buf) { free(bgra_buf); bgra_buf = NULL; }
    if (x11_lib) { dlclose(x11_lib); x11_lib = NULL; }
}
