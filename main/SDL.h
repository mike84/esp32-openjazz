#pragma once
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
struct SDL_Rect { int x,y,w,h; };
struct SDL_Color { uint8_t r,g,b,unused; };
struct SDL_PixelFormat { int colorkey; };
struct SDL_Surface {
    int w,h,pitch;
    void *pixels;
    SDL_Rect clip;
    SDL_PixelFormat fmt, *format;
    uint8_t map[256];
    bool mapped;
};
union SDL_Event { int type; };
enum {SDL_HWSURFACE, SDL_SRCCOLORKEY, SDL_LOGPAL, SDL_PHYSPAL, SDLK_DELETE=127, SDLK_BACKSPACE=8};
#define SDL_MUSTLOCK(x) false
#define SDL_LockSurface(x) ((void)0)
#define SDL_UnlockSurface(x) ((void)0)
#define SDL_GetError() "surface allocation failed"
#define SDL_MapRGB(...) 0
#define SDL_SetColorKey(s,f,i) ((s)->format->colorkey=(i))
SDL_Surface *SDL_CreateRGBSurface(int,int,int,int,int,int,int,int);
void SDL_FreeSurface(SDL_Surface*);
void SDL_SetClipRect(SDL_Surface*,const SDL_Rect*);
void SDL_FillRect(SDL_Surface*,const SDL_Rect*,int);
void SDL_BlitSurface(SDL_Surface*,const SDL_Rect*,SDL_Surface*,SDL_Rect*);
void SDL_SetPalette(SDL_Surface*,int,SDL_Color*,int,int);
void SDL_Flip(SDL_Surface*);
void SDL_Delay(int);
unsigned SDL_GetTicks();
