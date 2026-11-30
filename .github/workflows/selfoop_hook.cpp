// Self Alley-Oop hook for libnba2k20 (aarch64). Symbols resolved by name via dlsym (no hard-coded offsets).
// Needs Dobby (https://github.com/jmpews/Dobby) for inline hooks.
#include <dlfcn.h>
#include <jni.h>
#include <atomic>
#include <android/log.h>
#include "dobby.h"

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "SelfOop", __VA_ARGS__)

struct AI_PLAYER;  // opaque

// Signatures taken from the lib exports + disassembly.
using RunAlleyOopPass_t = int (*)(AI_PLAYER* passer, AI_PLAYER* receiver);
using ExecBHAction_t    = void (*)(int action, AI_PLAYER* ballhandler, AI_PLAYER* target);
using UpdateMoves_t     = void (*)();

static RunAlleyOopPass_t g_runOop;
static ExecBHAction_t    g_origExec;
static UpdateMoves_t     g_origUpdate;
static std::atomic<AI_PLAYER*> g_handler{nullptr};  // last ball handler seen
static std::atomic<bool>       g_pending{false};    // set by the overlay button

// Game thread: remember who the ball handler is whenever a ballhandler action runs.
static void hk_exec(int action, AI_PLAYER* bh, AI_PLAYER* tgt) {
    if (bh) g_handler.store(bh);
    g_origExec(action, bh, tgt);
}

// Game thread, once per frame: consume the button press here, never on the UI thread.
static void hk_update() {
    g_origUpdate();
    if (!g_pending.exchange(false)) return;
    AI_PLAYER* p = g_handler.load();
    if (!p) { LOGI("no ball handler captured yet - make a move first, then tap"); return; }
    int ok = g_runOop(p, p);  // passer == receiver -> self lob
    LOGI("BHV_RunAlleyOopPass(%p,%p) -> %d", (void*)p, (void*)p, ok);
}

static bool init() {
    void* h = dlopen("libnba2k20_clean_opt.so", RTLD_NOW | RTLD_NOLOAD);
    if (!h) { LOGI("game lib not loaded yet"); return false; }
    g_runOop   = (RunAlleyOopPass_t)dlsym(h, "_Z19BHV_RunAlleyOopPassP9AI_PLAYERS0_");
    void* exec = dlsym(h, "_Z28BHV_ExecuteBallhandlerAction18BALLHANDLER_ACTIONP9AI_PLAYERS1_");
    void* upd  = dlsym(h, "_Z15MVS_UpdateMovesv");
    if (!g_runOop || !exec || !upd) { LOGI("symbol lookup failed"); return false; }
    DobbyHook(exec, (void*)hk_exec,   (void**)&g_origExec);
    DobbyHook(upd,  (void*)hk_update, (void**)&g_origUpdate);
    LOGI("hooks installed");
    return true;
}

extern "C" {
JNIEXPORT jboolean JNICALL Java_com_selfoop_Hook_nativeInit(JNIEnv*, jclass) { return init(); }
JNIEXPORT void JNICALL Java_com_selfoop_Hook_nativeTrigger(JNIEnv*, jclass) { g_pending.store(true); }
}
