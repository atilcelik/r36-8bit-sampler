/* README ekran goruntulerini uretir: shots KLASOR (240x240 PPM yazar) */
#include <stdio.h>
#include "core.h"
static i16 b[8192]; static const char*O;
static void tap(int k){core_button(k,1);core_button(k,0);}
static void run(int ms){for(int i=0;i<ms/20;i++){core_render(b,882);core_tick(20);core_poll();}}
static void shot(const char*n){char p[400];snprintf(p,sizeof p,"%s/%s.ppm",O,n);FILE*f=fopen(p,"wb");if(!f)return;u32*x=core_draw();fprintf(f,"P6 240 240 255\n");
  for(int i=0;i<SCR*SCR;i++){fputc(x[i]>>16,f);fputc(x[i]>>8,f);fputc(x[i],f);}fclose(f);}
int main(int c,char**v){ if(c<2)return 1; O=v[1]; core_init(44100); core_boot(0,0,0);
  for(int i=0;i<3;i++)tap(B_DOWN); tap(B_START); run(900); shot("liste"); tap(B_START); for(int i=0;i<3;i++)tap(B_UP); tap(B_A); tap(B_R1);
  for(int i=0;i<4;i++)tap(B_DOWN); for(int i=0;i<3;i++)tap(B_RIGHT);
  tap(B_START); run(1060); shot("ritim");
  core_button(B_SELECT,1);core_button(B_SELECT,1);shot("select");core_button(B_SELECT,0);
  tap(B_R1); run(1200); tap(B_L2); core_button(B_DOWN,1);core_button(B_A,1);shot("pad");core_button(B_DOWN,0);core_button(B_A,0);tap(B_L2);
  run(400); tap(B_SELECT); tap(B_SELECT); core_button(B_Y,1);run(60);shot("nota");core_button(B_Y,0);tap(B_SELECT);tap(B_SELECT);tap(B_SELECT);
  tap(B_R1); for(int i=0;i<2;i++)tap(B_R2); tap(B_DOWN);tap(B_DOWN);tap(B_DOWN); run(2000); shot("ses");
  tap(B_R1); tap(B_START); tap(B_DOWN); tap(B_A); tap(B_START); run(2500); tap(B_DOWN); shot("sarki"); tap(B_START);tap(B_DOWN);tap(B_DOWN);tap(B_A);tap(B_RIGHT);tap(B_RIGHT);shot("wav"); return 0; }
