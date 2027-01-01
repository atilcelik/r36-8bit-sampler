/* Ekransiz testler: motor, kayit, WAV, tuslar. Ekran goruntusu ve WAV yazar. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"
static int bad; 
#define T(c) do{if(!(c)){printf("HATA satir %d: %s\n",__LINE__,#c);bad++;}}while(0)
static i16 b[44100*8]; static const char*O;
static void tap(int k){core_button(k,1);core_button(k,0);}
static void with(int m,int k){core_button(m,1);tap(k);core_button(m,0);}
static int peak(int n){core_render(b,n);int p=0;for(int i=0;i<n;i++)if(abs(b[i])>p)p=abs(b[i]);return p;}
static void shot(const char*n){char p[300];snprintf(p,300,"%s/%s.ppm",O,n);FILE*f=fopen(p,"wb");u32*x=core_draw();fprintf(f,"P6 240 240 255\n");for(int i=0;i<240*240;i++){fputc(x[i]>>16,f);fputc(x[i]>>8,f);fputc(x[i],f);}fclose(f);}
static void w32(u8*p,u32 v){p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24;}
static int mk(u8*w,int fmt,int bits,int ch,int sr,int fr){int by=bits/8,dl=fr*by*ch;memcpy(w,"RIFF",4);w32(w+4,36+dl);memcpy(w+8,"WAVEfmt ",8);w32(w+16,16);w[20]=fmt;w[21]=0;w[22]=ch;w[23]=0;w32(w+24,sr);w32(w+28,sr*by*ch);w[32]=by*ch;w[33]=0;w[34]=bits;w[35]=0;memcpy(w+36,"data",4);w32(w+40,dl);
  for(int i=0;i<fr*ch;i++){float s=((i/ch)/50)%2?.5f:-.5f;u8*p=w+44+i*by;if(fmt==3)memcpy(p,&s,4);else if(by==1)*p=128+(int)(s*127);else{int v=(int)(s*2147483000.);for(int k=0;k<by;k++)p[k]=v>>(8*(4-by+k));}}return 44+dl;}
int main(int c,char**v){ if(c<2)return 1; O=v[1]; core_init(44100);
  int n=core_state_size(); u8*z=malloc(n),*y=malloc(n); 
  T(peak(1000)==0); tap(B_R1); shot("ritim");
  tap(B_START); int p=peak(44100*8*60/118/2>44100*8?44100*8:44100*4); T(p>6000&&p<=32000);
  FILE*f=fopen("/tmp/groove.raw","wb");fwrite(b,2,44100*4,f);fclose(f);
  { int clip=0; for(int i=0;i<44100*4;i++)clip+=abs(b[i])>=32000; printf("tepe %d, kirpilan ornek %d\n",p,clip); T(clip<200);} 
  core_tick(16); shot("calarken"); tap(B_START); peak(88200); T(peak(4410)==0);
  /* adim yaz, geri al */
  memcpy(z,core_state(),n); tap(B_RIGHT);tap(B_A);T(memcmp(z,core_state(),n)); with(B_SELECT,B_A);T(!memcmp(z,core_state(),n));
  with(B_SELECT,B_B);with(B_SELECT,B_A);T(!memcmp(z,core_state(),n));
  /* kopyala / yapistir */
  with(B_SELECT,B_X);tap(B_R2);tap(B_R2);with(B_SELECT,B_Y);tap(B_START);T(peak(22050)>6000);tap(B_START);
  /* perde */
  tap(B_L2);tap(B_L2);tap(B_LEFT);core_button(B_X,1);core_button(B_UP,1);core_tick(500);core_tick(100);core_button(B_UP,0);shot("perde");core_button(B_X,0);
  core_button(B_SELECT,1);shot("select");core_button(B_SELECT,0);
  /* pad kaydi: bos desene kaydet */
  tap(B_R2);tap(B_R2);tap(B_R2); with(B_SELECT,B_B); memcpy(z,core_state(),n); tap(B_R1); tap(B_L2); peak(30000); tap(B_DOWN); int q=peak(4000);T(q>3000); shot("pad"); T(memcmp(z,core_state(),n));
  core_button(B_R2,1);core_button(B_LEFT,1);peak(40000);core_button(B_LEFT,0);core_button(B_R2,0);shot("seri");
  tap(B_SELECT);tap(B_UP);shot("nota");{int k=0;for(int i=0;i<16;i++){u8*s=core_state()+4+5+16+8*(24+9)+3*8*16*2+4*16*2+i*2;if(s[0]&&s[1]==5)k++;}T(k>=1);}tap(B_SELECT);tap(B_SELECT);tap(B_SELECT);tap(B_SELECT);tap(B_START);
  /* LEAD do notasi 261 Hz olmali */
  peak(88200);tap(B_L2);tap(B_START);tap(B_B);core_render(b,8820);{int k=0;for(int i=1;i<8820;i++)if(b[i-1]<=0&&b[i]>0)k++;printf("LEAD %d Hz\n",k*5);T(k*5>=255&&k*5<=270);}
  /* WAV bicimleri */
  u8*w=malloc(4000000); static const int F[][4]={{1,8,1,8000},{1,16,2,44100},{1,24,2,48000},{1,32,1,96000},{3,32,2,44100}};
  for(int i=0;i<5;i++){int l=mk(w,F[i][0],F[i][1],F[i][2],F[i][3],20000);char nm[20];snprintf(nm,20,"test%d.wav",i);T(core_add_wav(nm,w,l)==1);T(core_add_wav("kesik.wav",w,30)==0);
    for(int t=0;t<400;t++){int k=rand()%l;u8 o=w[k%60];w[k%60]=rand();core_add_wav("x",w,rand()%2000);w[k%60]=o;}}
  tap(B_R1); tap(B_LEFT); T(peak(4410)>1000); tap(B_DOWN);tap(B_DOWN);tap(B_DOWN);for(int i=0;i<5;i++)tap(B_LEFT); shot("ses");
  for(int i=0;i<300;i++){tap(B_DOWN);tap(i%3?B_RIGHT:B_LEFT);peak(200);}
  /* sarki sayfasi, kayit */
  tap(B_R1); shot("sarki"); 
  memcpy(z,core_state(),n);T(core_load_state(z,n)==1);T(!memcmp(z,core_state(),n));T(core_load_state(z,n-1)==0);
  /* WAV disa aktarma: sarki modunda zincir uzunlugu + kuyruk */
  {core_load_state(z,n);u8*s=core_state();s[6]=1;for(int i=0;i<16;i++)s[9+i]=i<3?i&1:255;double want=3*4*60.0/s[4]*44100;
   core_export_start();long tot=0;int k,pk=0;while((k=core_export(b,1024))){tot+=k;for(int i=0;i<k;i++)if(abs(b[i])>pk)pk=abs(b[i]);if(tot>44100*60)break;}
   printf("disa aktarma %.2f sn, zincir %.2f sn\n",tot/44100.,want/44100);T(tot>=want-2048&&tot<want+44100*5+4096);T(pk>4000);T(peak(4410)==0);tap(B_START);T(peak(44100*8)>3000);peak(44100*8);T(peak(4410*4)>0);tap(B_START);}
  /* bozuk kayit cokertmesin */
  for(int i=0;i<300;i++){for(int k=0;k<n;k++)y[k]=rand();memcpy(y,i&1?"R8S2":"R8S1",4);T(core_load_state(y,i&1?n:n-16));tap(B_START);peak(3000);core_draw();for(int k=0;k<5;k++){tap(B_R1);core_draw();}}
  /* sarki listesi: ilk acilis, eski kayit tasima */
  {static u8 disk[100][4000];static int have[100];int last=0;
   #define DRAIN() for(int q;(q=core_poll());){int c=q>>8,i=q&255;if(c==REQ_WRITE){memcpy(disk[i],core_song(i),n);have[i]=1;}else if(c==REQ_REMOVE)have[i]=0;else if(c==REQ_LAST)last=i;}
   #define CNT() ({int k=0;for(int i=1;i<100;i++)k+=have[i];k;})
   u8 old[4000];core_load_state(z,n);memcpy(old,core_state(),n);old[3]='1';memcpy(disk[1],old,n-16);have[1]=1;
   T(core_song_add(1,old,n-16)==1);T(core_song_add(5,(u8*)"bozuk",5)==0);
   u8 wrk[4000];memcpy(wrk,old,n-16);wrk[4]=99;core_boot(0,wrk,n-16);DRAIN();
   T(CNT()==13);T(!have[5]);T(last==14&&!memcmp(disk[13]+4,old+4,n-20)&&core_state()[4]==99);
   for(int i=0;i<5&&core_page()!=4;i++)tap(B_R1); T(core_page()==4);shot("liste");
   /* her hazir ritim ses versin, kirpilmasin */
   tap(B_DOWN);for(int i=1;i<=12;i++){if(!have[i])continue;tap(B_DOWN);tap(B_START);core_export_start();long tot=0;int k,pk=0,cl=0;while((k=core_export(b,4096))){tot+=k;for(int j=0;j<k;j++){int a=abs(b[j]);if(a>pk)pk=a;cl+=a>=32000;}}
     const char*ti=(char*)core_state()+n-16;printf("%2d %-15s bpm %3d  %5.1f sn tepe %5d kirpik %ld/binde\n",i,ti,core_state()[4],tot/44100.,pk,cl*1000L/tot);T(pk>8000);T(cl*1000L/tot<3);}
   DRAIN();
   /* degistir, baskasini ac, geri don: kayip yok */
   u8 e0=core_state()[4];with(B_SELECT,B_UP);tap(B_UP);tap(B_A);T(core_state()[4]!=e0+1);tap(B_DOWN);tap(B_A);T(core_state()[4]==e0+1);DRAIN();T(disk[last][4]==e0+1);
   /* kopya, sil, geri getir */
   int c0=CNT();tap(B_X);DRAIN();T(CNT()==c0+1);tap(B_Y);DRAIN();T(CNT()==c0+1);tap(B_Y);DRAIN();T(CNT()==c0);with(B_SELECT,B_A);DRAIN();T(CNT()==c0+1);
   /* hepsini sil: bos sarki kalir, hazirlar geri gelir */
   for(int i=0;i<40;i++){tap(B_DOWN);tap(B_Y);tap(B_Y);}DRAIN();T(CNT()>=1);
   for(int i=0;i<100;i++){tap(B_DOWN);tap(B_A);if(core_page()!=4)tap(B_L1);}DRAIN();T(CNT()>=12);
   T(!have[5]);
   /* yeniden acilis */
   int c1=CNT();for(int i=1;i<100;i++)if(have[i])T(core_song_add(i,disk[i],n));core_boot(last,0,0);DRAIN();T(CNT()==c1);
   /* ad */
   tap(B_L1);tap(B_A);tap(B_RIGHT);for(int i=0;i<4;i++)tap(B_B);shot("sarki");core_result(REQ_WRITE,3,0);shot("mesaj");
  }
  /* WAV adi */
  {u8 d[4000];core_load_state(z,n);memcpy(d,core_state(),n);char*ti=(char*)d+n-16,w[32];
   memcpy(ti,"\002ARKI/\001\003\004\005\006 ",13);ti[13]=0;core_load_state(d,n);core_wav_name(w);T(!strcmp(w,"SARKI_IGUOC"));
   memset(ti,0,16);core_load_state(d,n);core_wav_name(w);T(!strcmp(w,"SARKI"));
   strcpy(ti,"GECE");core_load_state(d,n);extern int core_page(void);
   for(int i=0;i<5&&core_page()!=3;i++)tap(B_R1);for(int i=0;i<6;i++){tap(B_DOWN);tap(B_A);char*x=(char*)core_state()+n-16;core_poll();tap(B_X);if(!strcmp(x,"ECE"))break;}
   char*x=(char*)core_state()+n-16;T(!strcmp(x,"ECE"));tap(B_RIGHT);tap(B_UP);T(!strcmp(x,"E\006E"));shot("wavadi");
   tap(B_B);T(!strcmp(x,"GECE"));while(core_poll());tap(B_A);tap(B_UP);tap(B_A);T(!strcmp(x,"\003ECE"));int q,e=0;while((q=core_poll()))if(q>>8==REQ_EXPORT)e++;T(e==1);
   core_result(REQ_EXPORT,0,2);shot("wavyazildi");}
  /* rastgele tus */
  core_load_state(z,n);for(int i=0;i<60000;i++){core_button(rand()%14,rand()&1);core_tick(rand()%40);core_render(b,rand()%600);if(i%7==0)core_draw();core_poll();}
  printf(bad?"%d HATA\n":"TUM TESTLER GECTI\n",bad); return bad; }
