#include "doomgeneric.h"
#include "doomkeys.h"

#include <emscripten.h>
#include <emscripten/html5.h>
#include <stdint.h>

#define KEY_QUEUE_SIZE 64

typedef struct {
    int pressed;
    unsigned char key;
} KeyEvent;

static KeyEvent key_queue[KEY_QUEUE_SIZE];
static int key_head = 0;
static int key_tail = 0;
static uint32_t rgba_buf[DOOMGENERIC_RESX * DOOMGENERIC_RESY];

EMSCRIPTEN_KEEPALIVE
void wasm_push_key(int pressed, int key) {
    int next = (key_head + 1) % KEY_QUEUE_SIZE;
    if (next != key_tail) {
        key_queue[key_head].pressed = pressed ? 1 : 0;
        key_queue[key_head].key = (unsigned char)key;
        key_head = next;
    }
}

void DG_Init(void) {
    EM_ASM({
        const c = Module.canvas;
        c.width = $0;
        c.height = $1;
        c.tabIndex = 0;
        c.style.imageRendering = "pixelated";
        c.style.outline = "none";
        c.focus();
        c.addEventListener("pointerdown", () => c.focus());

        Module._ctx = c.getContext("2d");
        Module._img = Module._ctx.createImageData($0, $1);

        const map = {
            ArrowUp: $2, KeyW: $2,
            ArrowDown: $3, KeyS: $3,
            ArrowLeft: $4, KeyA: $4,
            ArrowRight: $5, KeyD: $5,
            ControlLeft: $6, KeyJ: $6,
            Space: $7, KeyE: $7,
            ShiftLeft: $8, ShiftRight: $8,
            Enter: $9,
            Escape: $10,
            Tab: $11,
            KeyY: 121,
            KeyN: 110,
            Digit1: 49, Digit2: 50, Digit3: 51,
            Digit4: 52, Digit5: 53, Digit6: 54, Digit7: 55
        };

        const handle = (pressed) => (e) => {
            const k = map[e.code];
            if (!k) return;
            e.preventDefault();
            if (pressed && e.repeat) return;
            _wasm_push_key(pressed, k);
        };

        window.addEventListener("keydown", handle(1), { passive: false });
        window.addEventListener("keyup", handle(0), { passive: false });
    }, DOOMGENERIC_RESX, DOOMGENERIC_RESY,
       KEY_UPARROW, KEY_DOWNARROW, KEY_LEFTARROW, KEY_RIGHTARROW,
       KEY_FIRE, KEY_USE, KEY_RSHIFT, KEY_ENTER, KEY_ESCAPE, KEY_TAB);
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
