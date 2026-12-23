#include "doomgeneric.h"
#include "doomkeys.h"

#include <emscripten.h>
#include <emscripten/html5.h>
#include <stdint.h>
#include <string.h>

#define KEY_QUEUE_SIZE 64

typedef struct {
    int pressed;
    unsigned char key;
} KeyEvent;

static KeyEvent key_queue[KEY_QUEUE_SIZE];
static int key_head = 0;
static int key_tail = 0;
static uint32_t rgba_buf[DOOMGENERIC_RESX * DOOMGENERIC_RESY];

static void push_key(int pressed, unsigned char key) {
    int next = (key_head + 1) % KEY_QUEUE_SIZE;
    if (next != key_tail) {
        key_queue[key_head].pressed = pressed;
        key_queue[key_head].key = key;
        key_head = next;
    }
}

static unsigned char map_dom_key(const char *code) {
    if (strcmp(code, "ArrowUp") == 0 || strcmp(code, "KeyW") == 0) return KEY_UPARROW;
    if (strcmp(code, "ArrowDown") == 0 || strcmp(code, "KeyS") == 0) return KEY_DOWNARROW;
    if (strcmp(code, "ArrowLeft") == 0 || strcmp(code, "KeyA") == 0) return KEY_LEFTARROW;
    if (strcmp(code, "ArrowRight") == 0 || strcmp(code, "KeyD") == 0) return KEY_RIGHTARROW;
    if (strcmp(code, "ControlLeft") == 0 || strcmp(code, "KeyJ") == 0) return KEY_FIRE;
    if (strcmp(code, "Space") == 0 || strcmp(code, "KeyE") == 0) return KEY_USE;
    if (strcmp(code, "ShiftLeft") == 0 || strcmp(code, "ShiftRight") == 0) return KEY_RSHIFT;
    if (strcmp(code, "Enter") == 0) return KEY_ENTER;
    if (strcmp(code, "Escape") == 0) return KEY_ESCAPE;
    if (strcmp(code, "Tab") == 0) return KEY_TAB;
    if (strcmp(code, "KeyY") == 0) return 'y';
    if (strcmp(code, "KeyN") == 0) return 'n';
    return 0;
}

static EM_BOOL on_key(int event_type, const EmscriptenKeyboardEvent *e, void *user_data) {
    (void)user_data;
    unsigned char k = map_dom_key(e->code);
    if (k == 0) return EM_FALSE;
    push_key(event_type == EMSCRIPTEN_EVENT_KEYDOWN ? 1 : 0, k);
    return EM_TRUE;
}

void DG_Init(void) {
    EM_ASM({
        const c = Module.canvas;
        c.width = $0;
        c.height = $1;
        c.style.imageRendering = "pixelated";
        Module._ctx = c.getContext("2d");
        Module._img = Module._ctx.createImageData($0, $1);
    }, DOOMGENERIC_RESX, DOOMGENERIC_RESY);

    emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, EM_TRUE, on_key);
    emscripten_set_keyup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, EM_TRUE, on_key);
}

void DG_DrawFrame(void) {
    int count = DOOMGENERIC_RESX * DOOMGENERIC_RESY;
    for (int i = 0; i < count; i++) {
        uint32_t px = DG_ScreenBuffer[i];
        uint32_t r = (px >> 16) & 0xFF;
        uint32_t g = (px >> 8) & 0xFF;
        uint32_t b = px & 0xFF;
        rgba_buf[i] = (0xFFu << 24) | (b << 16) | (g << 8) | r;
    }

    EM_ASM({
        const view = HEAPU8.subarray($0, $0 + $1);
        Module._img.data.set(view);
        Module._ctx.putImageData(Module._img, 0, 0);
    }, rgba_buf, count * 4);
}

void DG_SleepMs(uint32_t ms) {
    (void)ms;
}

uint32_t DG_GetTicksMs(void) {
    return (uint32_t)emscripten_get_now();
}

int DG_GetKey(int *pressed, unsigned char *doomKey) {
    if (key_tail == key_head) return 0;
    *pressed = key_queue[key_tail].pressed;
    *doomKey = key_queue[key_tail].key;
    key_tail = (key_tail + 1) % KEY_QUEUE_SIZE;
    return 1;
}

void DG_SetWindowTitle(const char *title) {
    emscripten_set_window_title(title);
}

int main(int argc, char **argv) {
    doomgeneric_Create(argc, argv);
    emscripten_set_main_loop(doomgeneric_Tick, 0, 1);
    return 0;
}
