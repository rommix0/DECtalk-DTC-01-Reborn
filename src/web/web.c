/* The WebAssembly build's entry points (src/web/build.sh): the speech engine (src/speech/engine.h) with the library's
 * fixes, spoken into one buffer. The page (index.html) calls web_init once per instance, then web_speak per text.
 * One engine per instance: to switch firmware, the page makes a new instance.
 *
 * web_init and web_speak run the tasks, which are fibers (src/kernel/kernel.c), so the page calls them with
 * ccall(..., { async: true }). Under Asyncify their return value does not come back through that call: each one
 * leaves its result for web_result instead. */
#include <stdlib.h>
#include <string.h>
#include <emscripten/emscripten.h>
#include "../speech/engine.h"
#include "../speech/dsp_synth.h"

#define CHUNK 4096
#define MAX_SAMPLES (10000L * 60 * 10)          /* 10 minutes: a runaway */

static long g_result;
static int16_t *g_pcm;
static long g_n, g_cap;
static char *g_con;                             /* the console: [:dv list], DT_LOG text */
static int g_ncon, g_capcon;
static char g_phon[16384];

static void console(void *ctx, int c)
{
    (void)ctx;
    if (g_ncon + 2 > g_capcon) {
        int cap = g_capcon ? 2 * g_capcon : 1024;
        char *b = (char *)realloc(g_con, (size_t)cap);
        if (!b) return;
        g_con = b;
        g_capcon = cap;
    }
    g_con[g_ncon++] = (char)c;
    g_con[g_ncon] = 0;
}

/* result: 1, or 0 if a task cannot start */
EMSCRIPTEN_KEEPALIVE void web_init(int v20)
{
    engine_hooks_t h;
    memset(&h, 0, sizeof h);
    h.console = console;
    g_result = engine_init(DSP_FIX_FIRST_PERIOD | DSP_FIX_ROUND | DSP_FIX_TONE | ENGINE_FIX_MARKS | ENGINE_FIX_SPLIT |
                           (v20 ? ENGINE_V20 : 0), &h);
}

/* Speaks text to the end (as TTS_FORCE: a CTRL-K ends the clause). result: the samples' count, -1 if out of memory. */
EMSCRIPTEN_KEEPALIVE void web_speak(const char *text)
{
    g_n = 0;
    g_ncon = 0;
    if (g_con) g_con[0] = 0;
    engine_convert_begin(0);
    engine_write(text, (int)strlen(text));
    engine_write("\x0b", 1);
    for (;;) {
        int n;
        if (g_n + CHUNK > g_cap) {
            long cap = g_cap ? 2 * g_cap : 1L << 16;
            int16_t *b = (int16_t *)realloc(g_pcm, (size_t)cap * sizeof *b);
            if (!b) { engine_convert_end(g_phon, sizeof g_phon); g_result = -1; return; }
            g_pcm = b;
            g_cap = cap;
        }
        n = engine_run(g_pcm + g_n, CHUNK);
        g_n += n;
        if ((n < CHUNK && engine_quiet()) || g_n > MAX_SAMPLES) break;
    }
    engine_convert_end(g_phon, sizeof g_phon);
    g_result = g_n;
}

EMSCRIPTEN_KEEPALIVE long web_result(void) { return g_result; }
EMSCRIPTEN_KEEPALIVE int16_t *web_pcm(void) { return g_pcm; }
EMSCRIPTEN_KEEPALIVE const char *web_phonemes(void) { return g_phon; }
EMSCRIPTEN_KEEPALIVE const char *web_console(void) { return g_con ? g_con : ""; }
