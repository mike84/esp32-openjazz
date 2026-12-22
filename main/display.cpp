// OpenJazz ESP32-S3 backend. GPL-2.0-only.
#include "board.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "io/gfx/video.h"
#include <algorithm>


static uint16_t colors[256];
static SDL_Rect intersect(SDL_Rect a, SDL_Rect b) {
    int x = std::max(a.x, b.x), y = std::max(a.y, b.y);
    return {x, y, std::max(0, std::min(a.x+a.w, b.x+b.w)-x),
                  std::max(0, std::min(a.y+a.h, b.y+b.h)-y)};
}
SDL_Surface *SDL_CreateRGBSurface(int,int w,int h,int,int,int,int,int) {
    auto *s = new SDL_Surface{};
    s->pitch = s->w = w;
    s->h = h;
    s->pixels = heap_caps_calloc(std::max(w*h,1), 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if(!s->pixels){ delete s; throw E_VIDEO; }
    s->format = &s->fmt;
    s->fmt.colorkey = -1;
    SDL_SetClipRect(s, nullptr);
    return s;
}
void SDL_FreeSurface(SDL_Surface *s) {
    if(s) { free(s->pixels); delete s; }
}
void SDL_SetClipRect(SDL_Surface *s, const SDL_Rect *r) {
    SDL_Rect full{0,0,s->w,s->h};
    s->clip = r ? intersect(full,*r) : full;
}
void SDL_FillRect(SDL_Surface *s,const SDL_Rect *r,int color) {
    SDL_Rect a = r ? intersect(s->clip,*r) : s->clip;
    if(!a.w || !a.h) return;
    auto *p = (uint8_t*)s->pixels + a.y*s->pitch + a.x;
    for(int y=0;y<a.h;y++,p+=s->pitch) memset(p,color,a.w);
}
void SDL_BlitSurface(SDL_Surface *s,const SDL_Rect *src,SDL_Surface *d,SDL_Rect *dst) {
    SDL_Rect crop = src ? *src : SDL_Rect{0,0,s->w,s->h};
    SDL_Rect in = intersect(crop,{0,0,s->w,s->h});
    int x = (dst ? dst->x : 0) + in.x - crop.x;
    int y = (dst ? dst->y : 0) + in.y - crop.y;
    SDL_Rect out = intersect({x,y,in.w,in.h}, d->clip);
    if(dst) *dst=out;
    if(!out.w || !out.h) return;
    auto *from=(uint8_t*)s->pixels + (in.y+out.y-y)*s->pitch + in.x+out.x-x;
    auto *to=(uint8_t*)d->pixels + out.y*d->pitch + out.x;
    int key=s->fmt.colorkey;
    bool reverse = s==d && to>from;
    for(int i=0;i<out.h;i++) {
        int row = reverse ? out.h-1-i : i;
        uint8_t *p=from+row*s->pitch,*q=to+row*d->pitch;
        if(key<0 && !s->mapped) memmove(q,p,out.w);
        else for(int col=0;col<out.w;col++) {
            int k = reverse ? out.w-1-col : col;
            uint8_t v=p[k];
            if(v!=key) q[k]=s->mapped ? s->map[v] : v;
        }
    }
}
void SDL_SetPalette(SDL_Surface *s,int mode,SDL_Color *pal,int first,int size) {
    if (mode==SDL_PHYSPAL) {
        for(int i=0;i<size;i++){
            SDL_Color c=pal[i];
            // Store big-endian RGB565 for the SPI wire order.
            uint16_t rgb=((c.r&248)<<8)|((c.g&252)<<3)|(c.b>>3);
            colors[first+i]=uint16_t((rgb<<8)|(rgb>>8));
        }
    } else {
        for(int i=0;i<size;i++) s->map[first+i]=pal[i].r;
        s->mapped=false;
        for(int i=0;i<256;i++) if(s->map[i]!=i){s->mapped=true; break;}
    }
}
bool Video::init(SetupOptions) {
    canvasW=SW; canvasH=SH;
    screen=canvas=createSurface(nullptr,SW,SH);
    return screen != nullptr;
}
void Video::setTitle(const char*) {}
void SDL_Flip(SDL_Surface *s) {
    board_present(static_cast<uint8_t*>(s->pixels), colors);
}
unsigned SDL_GetTicks(){return esp_timer_get_time()/1000;}
void SDL_Delay(int ms){if(ms>0) vTaskDelay(pdMS_TO_TICKS(ms));}
