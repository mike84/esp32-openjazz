// OpenJazz ESP32-S3 single-player entry point. GPL-2.0-only.
#include "board.h"
#include "esp_system.h"
#include "esp_log.h"
#include <cstdio>
#include "game/game.h"
#include "io/controls.h"
#include "io/file.h"
#include "io/gfx/video.h"
#include "io/log.h"
#include "io/sound.h"
#include "util.h"
#include <cstdarg>
#include <cstring>

void loadAssets();
Log::Log() {}
Log::~Log() {}
void Log::log(int severity,const char*,int,const char *fmt,...) {
    if(severity<LL_WARN) return;
    va_list arg;
    va_start(arg,fmt);
    vprintf(fmt,arg);
    va_end(arg);
    puts("");
}
Controls::Controls() {}
void Controls::loop() {
    uint32_t pad=board_keys();
    if(pad & KEY_RESET) { closeAudio(); esp_restart(); }
    static const uint32_t bindings[CONTROLS] = {
        KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT,
        KEY_A, KEY_A, KEY_B | KEY_R, KEY_L, KEY_A, KEY_SKIP,
        0,0,0,0,0,0, KEY_START, KEY_A, KEY_B
    };
    for(int i=0;i<CONTROLS;i++){
        auto &c=controlstates[i];
        if(!(pad & bindings[i])) c.time=0;
        c.state=(pad & bindings[i]) && c.time<=globalTicks;
    }
}
bool Controls::getState(int i){return controlstates[i].state;}
bool Controls::release(int i){
    auto &c=controlstates[i];
    if(!c.state) return false;
    c.time=(i==C_PAUSE || i==C_CHANGE) ? UINT32_MAX : globalTicks+T_KEY;
    c.state=false;
    return true;
}
bool Controls::getCursor(int&,int&){return false;}
bool Controls::wasCursorReleased(){return false;}
int loop(LoopType,PaletteEffect *effects,bool stopped){
    unsigned prev=globalTicks;
    globalTicks=SDL_GetTicks();
    video.flip(globalTicks-prev,effects,stopped);
    controls.loop();
    return E_NONE;
}
extern "C" void app_main() {
    if (!board_init()) {
        board_error(1);
        return;
    }
    try {
        gamePaths.add(createString(GAME_DIR),PATH_TYPE_GAME|PATH_TYPE_SYSTEM);
        if(!video.init(SetupOptions{})) throw E_VIDEO;
        loadAssets();
        openAudio();
        ESP_LOGI("OpenJazz", "Starting episode 1");
        LocalGame game("LEVEL0.000",difficultyType::Normal);
        int result=game.play();
        if(result<E_RETURN) throw result;
    } catch(int e) {
        closeAudio();
        ESP_LOGE("OpenJazz", "Error %d. Check the full extracted game in " GAME_DIR, e);
        board_error(2);
        return;
    }
    closeAudio();
    esp_restart();
}
