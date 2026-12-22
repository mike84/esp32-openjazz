// OpenJazz ESP32-S3 audio, tracker playback through OpenJazz's bundled libxmp.
// GPL-2.0-only.
#include "board.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "io/sound.h"
#include "io/file.h"
#include "xmp.h"
#include <algorithm>
#include <atomic>
#include <cstring>

namespace {
constexpr int rate=MIX_RATE;
struct Sample { char name[13]; int8_t *pcm; int len; };
struct Voice { Sample *sample; uint32_t pos, delta; bool playing; };
Sample samples[SE::MAX]{};
Voice voices[SE::MAX]{};
int n;
SemaphoreHandle_t lock;
struct Guard {
    Guard(){xSemaphoreTake(lock,portMAX_DELAY);}
    ~Guard(){xSemaphoreGive(lock);}
};
xmp_context ctx;
bool playing, paused;
MusicTempo tempo;
char song[32];
std::atomic<bool> run, active;

void mix(void*){
    int16_t mono[256];
    int32_t accum[256];
    while(run) {
        {
            Guard guard;
            memset(mono,0,sizeof mono);
            if(playing && !paused) xmp_play_buffer(ctx,mono,sizeof mono,0);
            for(int i=0;i<256;i++) accum[i]=mono[i];
            for(auto &v:voices){
                if(!v.playing) continue;
                for(int i=0;i<256;i++){
                    unsigned j=v.pos>>12;
                    if(j >= (unsigned)v.sample->len){v.playing=false;break;}
                    accum[i]+=v.sample->pcm[j]*96;
                    v.pos+=v.delta;
                }
            }
        }
        for(int i=0;i<256;i++){
            int16_t s=std::clamp<int32_t>(accum[i],-32768,32767);
            mono[i]=s;
        }
        board_audio(mono,256);
    }
    active=false;
    vTaskDelete(nullptr);
}
}
void openAudio(){
    lock=xSemaphoreCreateMutex();
    if(!lock) throw E_DATA;
    if(!board_has_audio()) return;
    ctx=xmp_create_context();
    File f("SOUNDS.000",PATH_TYPE_GAME);
    int size=f.getSize();
    if(size < 22) throw E_DATA;
    f.seek(size-4,true);
    int table=f.loadInt();
    if(table<0 || table>=size-4 || (size-table-4)%18 || (size-table-4)/18>=SE::MAX) throw E_DATA;
    n=(size-table-4)/18;
    for(int i=0;i<n;i++){
        f.seek(table+i*18,true);
        char *name=f.loadString(12);
        memcpy(samples[i].name,name,13);
        delete[] name;
        int offset=f.loadInt(), len=f.loadShort();
        if(offset<0 || len<0 || offset>table-len) throw E_DATA;
        f.seek(offset,true);
        samples[i].pcm=(int8_t*)f.loadBlock(len);
        samples[i].len=len;
    }
    resampleSounds();
    run=true;
    active=true;
    if(xTaskCreatePinnedToCore(mix,"jazz-mix",12288,nullptr,3,nullptr,1)!=pdPASS){
        active=false;
        throw E_DATA;
    }
    ESP_LOGI("audio","Jazz sound bank: %d clips, mixer %d",n,(int)active.load());
}
void closeAudio(){
    run=false;
    while(active) vTaskDelay(pdMS_TO_TICKS(10));
}
void resampleSound(int index,const char *name,int freq){
    if(index<0 || index+1>=SE::MAX) return;
    Guard g;
    auto &v=voices[index+1];
    v={};
    if(!name || !*name || freq<=0) return;
    for(int i=0;i<n;i++)
        if(!strcmp(name,samples[i].name)){
            v.sample=&samples[i];
            v.delta=(uint32_t(freq)<<12)/rate;
            break;
        }
}
void resampleSounds(){
    for(int i=0;i<n;i++) resampleSound(i,samples[i].name,11025);
}
void playSound(SE::Type id){
    if(!isValidSoundIndex(id)) return;
    Guard g;
    auto &v=voices[id];
    if(v.sample){v.pos=0;v.playing=true;}
}
bool isSoundPlaying(SE::Type id){
    Guard g;
    return isValidSoundIndex(id) && voices[id].playing;
}
void stopMusic(){
    Guard g;
    if(playing){xmp_end_player(ctx);xmp_release_module(ctx);}
    playing=false;
    *song=0;
}
void playMusic(const char *name,bool restart){
    if(!ctx || !name || (!restart && !strcmp(song,name))) return;
    stopMusic();
    try{
        File f(name,PATH_TYPE_GAME);
        int size=f.getSize();
        if(size<=0 || size>1024*1024) return;
        auto *data=f.loadBlock(size);
        Guard g;
        int rc=xmp_load_module_from_memory(ctx,data,size);
        delete[] data;
        if(rc!=0){ESP_LOGW("audio","Cannot decode %s (%d)",name,rc);return;}
        if(xmp_start_player(ctx,rate,XMP_FORMAT_MONO)!=0){xmp_release_module(ctx);return;}
        xmp_set_player(ctx,XMP_PLAYER_INTERP,XMP_INTERP_LINEAR);
        xmp_set_player(ctx,XMP_PLAYER_DSP,0);
        snprintf(song,sizeof song,"%s",name);
        playing=true;
        paused=false;
        ESP_LOGI("audio","Jazz music %s",song);
    }catch(int){ESP_LOGW("audio","Missing music %s",name);}
}
void pauseMusic(bool p){Guard g;paused=p;}
MusicTempo getMusicTempo(){return tempo;}
void setMusicTempo(MusicTempo t){
    Guard g;
    tempo=t;
    if(playing) xmp_set_tempo_factor_relative(ctx,t==MusicTempo::FAST?0.66:1.);
}
