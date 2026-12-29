/* Original synthetic SDL event stream. Run with our host module preloaded. */
#include <SDL.h>
#include <assert.h>
static void push(int b,int down){SDL_Event e={0}; e.type=down?SDL_CONTROLLERBUTTONDOWN:SDL_CONTROLLERBUTTONUP;e.cbutton.button=b;e.cbutton.which=77;e.cbutton.state=down;assert(SDL_PushEvent(&e)==1);}
static int take(int type,int button){SDL_Event e;for(int i=0;i<4;i++){if(SDL_PollEvent(&e))return e.type==(unsigned)type && e.cbutton.button==button;}return type==0;}
int main(void){assert(SDL_Init(SDL_INIT_EVENTS)==0);
 push(1,1);assert(take(SDL_CONTROLLERBUTTONDOWN,1));SDL_Delay(85);assert(take(SDL_CONTROLLERBUTTONUP,1));SDL_Delay(85);assert(take(SDL_CONTROLLERBUTTONDOWN,1));push(1,0);assert(take(SDL_CONTROLLERBUTTONUP,1));SDL_Delay(85);assert(take(0,0));
 push(2,1);assert(take(SDL_CONTROLLERBUTTONDOWN,2));push(2,0);assert(take(0,0));SDL_Delay(85);assert(take(SDL_CONTROLLERBUTTONUP,2));push(2,1);assert(take(0,0));push(2,0);assert(take(0,0));SDL_Delay(85);assert(take(0,0));
 push(3,1);assert(take(SDL_CONTROLLERBUTTONDOWN,3));push(3,0);assert(take(SDL_CONTROLLERBUTTONUP,3));SDL_Quit();}
