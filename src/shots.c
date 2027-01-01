/* README ekran goruntulerini uretir: shots KLASOR (240x240 PPM yazar) */
#include <stdio.h>
#include "core.h"
static i16 b[8192]; static const char*O;
static void tap(int k){core_button(k,1);core_button(k,0);}
static void run(int ms){for(int i=0;i<ms/20;i++){core_render(b,882);core_tick(20);core_poll();}}
static void shot(const char*n){char p[400];snprintf(p,sizeof p,"%s/%s.ppm",O,n);FILE*f=fopen(p,"wb");if(!f)return;u32*x=core_draw();fprintf(f,"P6 240 240 255\n");
  for(int i=0;i<SCR*SCR;i++){fputc(x[i]>>16,f);fputc(x[i]>>8,f);fputc(x[i],f);}fclose(f);}
static void adimlar(void){
  /* adim adim anlatim: docs/adimlar */
  core_init(44100);core_boot(0,0,0);run(20);
  shot("01-liste");
  for(int i=0;i<10;i++)tap(B_DOWN); tap(B_START);run(3000);shot("02-cal");tap(B_START);
  for(int i=0;i<11;i++)tap(B_UP); shot("03-yeni"); tap(B_A);run(2000); tap(B_R1); shot("04-bos");
  for(int i=0;i<4;i++){tap(B_A);for(int k=0;k<4;k++)tap(B_RIGHT);}
  tap(B_DOWN);for(int k=0;k<4;k++)tap(B_RIGHT);tap(B_A);for(int k=0;k<8;k++)tap(B_RIGHT);shot("05-yaz");tap(B_B);
  tap(B_DOWN);for(int i=0;i<8;i++){for(int k=0;k<2;k++)tap(B_RIGHT);tap(B_A);} shot("06-vurgu");
  tap(B_DOWN);tap(B_DOWN);for(int k=0;k<4;k++)tap(B_RIGHT);tap(B_A);for(int k=0;k<6;k++)tap(B_RIGHT);tap(B_A);
  core_button(B_X,1);for(int i=0;i<7;i++)tap(B_UP);shot("07-nota");core_button(B_X,0);
  core_button(B_SELECT,1);tap(B_X);core_button(B_SELECT,0);shot("08-kopyala");run(2000);
  tap(B_R2);core_button(B_SELECT,1);tap(B_Y);shot("09-yapistir");core_button(B_SELECT,0);run(2000);
  tap(B_R1);shot("10-pad");tap(B_L2);run(1200);core_button(B_DOWN,1);core_button(B_X,1);shot("11-kayit");core_button(B_DOWN,0);core_button(B_X,0);tap(B_L2);
  tap(B_SELECT);run(200);core_button(B_UP,1);run(40);shot("12-nota-modu");core_button(B_UP,0);for(int i=0;i<4;i++)tap(B_SELECT);tap(B_START);
  tap(B_R1);while(core_poll()); for(int i=0;i<4;i++)tap(B_R2); shot("13-ses");
  tap(B_DOWN);tap(B_DOWN);tap(B_DOWN);for(int i=0;i<4;i++)tap(B_LEFT);tap(B_A);run(60);shot("14-bit");
  {static u8 w[44+22050*2]={'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,1,0,0x22,0x56,0,0,0x44,0xAC,0,0,2,0,16,0,'d','a','t','a',0x44,0xAC,0,0};
   for(int i=0;i<22050;i++){int e=30000-30000*i/22050,a=(i/(40+i/400))%2?e:-e;if((i/2700)%2)a/=5;w[44+i*2]=a;w[45+i*2]=a>>8;}
   core_add_wav("SESIM.wav",w,sizeof w);}
  tap(B_UP);tap(B_UP);tap(B_UP);tap(B_LEFT);shot("15-wav-kaynak");
  tap(B_R1); shot("16-ad");
  tap(B_DOWN);if(!core_state()[6])tap(B_A);tap(B_DOWN);for(int i=0;i<3;i++){tap(B_RIGHT);tap(B_A);if(i%2==0)tap(B_A);}shot("17-zincir");
  tap(B_DOWN);tap(B_DOWN);tap(B_A);tap(B_RIGHT);shot("18-wav-adi");tap(B_A);while(core_poll());core_result(REQ_EXPORT,0,1);shot("19-yazildi");run(5000);
  tap(B_R1);tap(B_Y);shot("20-sil");tap(B_Y);shot("21-silindi");run(2000);core_button(B_SELECT,1);shot("22-geri-menu");tap(B_A);core_button(B_SELECT,0);shot("23-geri-geldi");
}
int main(int c,char**v){ if(c<2)return 1; O=v[1]; if(c>2){adimlar();return 0;} core_init(44100); core_boot(0,0,0);
  for(int i=0;i<3;i++)tap(B_DOWN); tap(B_START); run(900); shot("liste"); tap(B_START); for(int i=0;i<3;i++)tap(B_UP); tap(B_A); tap(B_R1);
  for(int i=0;i<4;i++)tap(B_DOWN); for(int i=0;i<3;i++)tap(B_RIGHT);
  tap(B_START); run(1060); shot("ritim");
  core_button(B_SELECT,1);core_button(B_SELECT,1);shot("select");core_button(B_SELECT,0);
  tap(B_R1); run(1200); tap(B_L2); core_button(B_DOWN,1);core_button(B_A,1);shot("pad");core_button(B_DOWN,0);core_button(B_A,0);tap(B_L2);
  run(400); tap(B_SELECT); tap(B_SELECT); core_button(B_Y,1);run(60);shot("nota");core_button(B_Y,0);tap(B_SELECT);tap(B_SELECT);tap(B_SELECT);
  tap(B_R1); for(int i=0;i<2;i++)tap(B_R2); tap(B_DOWN);tap(B_DOWN);tap(B_DOWN); run(2000); shot("ses");
  tap(B_R1); tap(B_START); tap(B_DOWN); tap(B_A); tap(B_START); run(2500); tap(B_DOWN); shot("sarki"); tap(B_START);tap(B_DOWN);tap(B_DOWN);tap(B_A);tap(B_RIGHT);tap(B_RIGHT);shot("wav");
  return 0; }
