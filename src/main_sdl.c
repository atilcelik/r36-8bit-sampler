/* ArkOS / masaustu on yuzu. Kullanim: sampler [veri_klasoru] [--shot onek] */
#include <SDL2/SDL.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include "core.h"

static char root[512]=".";
static SDL_AudioDeviceID dev;
static void audio(void*u,Uint8*s,int len){ (void)u;
  i16*o=(i16*)s; int n=len/4; core_render(o,n);
  for(int i=n-1;i>=0;i--)o[i*2]=o[i*2+1]=o[i]; }

static u8*slurp(const char*p,long*n,long max){
  FILE*f=fopen(p,"rb"); if(!f)return 0; fseek(f,0,SEEK_END); *n=ftell(f); rewind(f);
  if(*n<=0||*n>max){fclose(f);return 0;} u8*b=malloc(*n);
  if(b&&fread(b,1,*n,f)!=(size_t)*n){free(b);b=0;} fclose(f); return b; }
static int cmp(const void*a,const void*b){return strcasecmp(*(char*const*)a,*(char*const*)b);}
static int scan(const char*dir,int depth){
  DIR*d=opendir(dir); if(!d)return 0; char**l=0; int n=0,ok=0; struct dirent*e;
  while((e=readdir(d))){if(e->d_name[0]=='.')continue; l=realloc(l,(n+1)*sizeof*l); l[n++]=strdup(e->d_name);} closedir(d);
  if(n)qsort(l,n,sizeof*l,cmp);
  for(int i=0;i<n;i++){char p[1024]; snprintf(p,sizeof p,"%s/%s",dir,l[i]); struct stat st;
    if(!stat(p,&st)){ if(S_ISDIR(st.st_mode)){if(depth<2)ok+=scan(p,depth+1);}
      else{size_t k=strlen(l[i]); if(k>4&&!strcasecmp(l[i]+k-4,".wav")){long len;u8*b=slurp(p,&len,64L<<20);
        if(b&&core_add_wav(l[i],b,(int)len))ok++; else fprintf(stderr,"atlandi: %s\n",p); free(b);}}}
    free(l[i]);}
  free(l); return ok; }
static void songPath(char*o,size_t n,int slot){ snprintf(o,n,"%s/songs/song%d.r8s",root,slot); }
/* Once gecici dosyaya yazar, sonra adini degistirir: yarim kayit eskisini bozmaz. */
static int put(const char*p,const void*d,size_t n){
  char t[640]; snprintf(t,sizeof t,"%s.tmp",p); FILE*f=fopen(t,"wb"); if(!f)return 0;
  int ok=fwrite(d,1,n,f)==n&&!fflush(f)&&!fsync(fileno(f)); if(fclose(f))ok=0;
  if(ok&&rename(t,p))ok=0; if(!ok){fprintf(stderr,"yazilamadi: %s: %s\n",p,strerror(errno));unlink(t);} return ok; }
/* Kayit isteklerini yerine getirir; baska istek varsa onu dondurur. */
static int store(void){
  for(int k=0;k<300;k++){
    SDL_LockAudioDevice(dev); int q=core_poll(); SDL_UnlockAudioDevice(dev);
    int code=q>>8,s=q&255,ok; char p[600];
    if(code==REQ_WRITE){songPath(p,sizeof p,s);ok=put(p,core_song(s),core_state_size());}
    else if(code==REQ_REMOVE){songPath(p,sizeof p,s);ok=!unlink(p)||errno==ENOENT;}
    else if(code==REQ_LAST){char n[8];int l=snprintf(n,sizeof n,"%d\n",s);snprintf(p,sizeof p,"%s/songs/last.txt",root);ok=put(p,n,l);}
    else return q;
    SDL_LockAudioDevice(dev); core_result(code,s,ok); SDL_UnlockAudioDevice(dev);
  } return 0; }
static void library(void){
  char p[600],q[620]; long n; u8*b; int last=0;
  for(int i=1;i<=SONGS;i++){ songPath(p,sizeof p,i); if(access(p,F_OK))continue; b=slurp(p,&n,1<<20);
    if(!core_song_add(i,b?b:(const u8*)"",b?(int)n:0))fprintf(stderr,"okunamayan sarki: %s\n",p); free(b); }
  snprintf(p,sizeof p,"%s/songs/last.txt",root); FILE*f=fopen(p,"r"); if(f){if(fscanf(f,"%d",&last)!=1)last=0;fclose(f);}
  snprintf(p,sizeof p,"%s/songs/auto.r8s",root); b=last?0:slurp(p,&n,1<<20);
  core_boot(last,b,b?(int)n:0); store();
  if(b){snprintf(q,sizeof q,"%s.eski",p);rename(p,q);free(b);} }

static void le(u8*p,u32 v,int n){while(n--){*p++=(u8)v;v>>=8;}}
/* Parcayi root/wav/SARKI ADI.wav olarak yazar. Ayni ad varsa "SARKI ADI 2.wav" olur, eskisi ezilmez.
   Kacinci dosya oldugunu, hata olursa 0 dondurur. */
static int export_wav(int rate){
  char p[640],nm[32]; int no=1; snprintf(p,sizeof p,"%s/wav",root); mkdir(p,0755); core_wav_name(nm);
  for(;no<1000;no++){if(no==1)snprintf(p,sizeof p,"%s/wav/%s.wav",root,nm);else snprintf(p,sizeof p,"%s/wav/%s %d.wav",root,nm,no);if(access(p,F_OK))break;} if(no==1000)return 0;
  FILE*f=fopen(p,"wb"); if(!f)return 0;
  u8 h[44]="RIFF....WAVEfmt "; u32 by=0; int n,ok=fwrite(h,1,44,f)==44; i16 b[1024];
  SDL_PauseAudioDevice(dev,1);                          /* callback durur, kilit tutmaya gerek yok */
  core_export_start();
  while((n=core_export(b,1024))){ if(ok&&fwrite(b,2,n,f)!=(size_t)n)ok=0; by+=(u32)n*2; }
  SDL_PauseAudioDevice(dev,0);
  le(h+4,36+by,4);le(h+16,16,4);le(h+20,1,2);le(h+22,1,2);le(h+24,rate,4);le(h+28,rate*2,4);le(h+32,2,2);le(h+34,16,2);memcpy(h+36,"data",4);le(h+40,by,4);
  if(fseek(f,0,SEEK_SET)||fwrite(h,1,44,f)!=44||fflush(f)||fsync(fileno(f)))ok=0; if(fclose(f))ok=0;
  if(!ok){unlink(p);return 0;} fprintf(stderr,"yazildi: %s\n",p); return no; }

static int keymap(int k){ switch(k){
  case SDLK_UP:return B_UP;case SDLK_DOWN:return B_DOWN;case SDLK_LEFT:return B_LEFT;case SDLK_RIGHT:return B_RIGHT;
  case SDLK_z:return B_A;case SDLK_x:return B_B;case SDLK_a:return B_X;case SDLK_s:return B_Y;case SDLK_q:return B_L1;case SDLK_w:return B_R1;
  case SDLK_e:return B_L2;case SDLK_r:return B_R2;case SDLK_RETURN:return B_START;case SDLK_BACKSPACE:return B_SELECT;} return -1; }
static void button(int b,int d){SDL_LockAudioDevice(dev);core_button(b,d);SDL_UnlockAudioDevice(dev);}

int main(int c,char**v){
  int maxMs=0;
  for(int i=1;i<c;i++){ if(!strcmp(v[i],"--ms")&&i+1<c)maxMs=atoi(v[++i]); else snprintf(root,sizeof root,"%s",v[i]); }
  char p[600]; mkdir(root,0755); snprintf(p,sizeof p,"%s/songs",root); mkdir(p,0755); snprintf(p,sizeof p,"%s/samples",root); mkdir(p,0755);
  if(SDL_Init(SDL_INIT_VIDEO)){fprintf(stderr,"SDL_Init: %s\n",SDL_GetError());return 1;}
  if(SDL_InitSubSystem(SDL_INIT_AUDIO))fprintf(stderr,"ses: %s\n",SDL_GetError());
  if(SDL_InitSubSystem(SDL_INIT_JOYSTICK))fprintf(stderr,"kumanda: %s\n",SDL_GetError());
  SDL_DisplayMode dm={0}; SDL_GetCurrentDisplayMode(0,&dm); int W=dm.w>0?dm.w:720,H=dm.h>0?dm.h:720;
  SDL_Window*w=SDL_CreateWindow("8 Bit Sampler",0,0,W,H,SDL_WINDOW_FULLSCREEN|SDL_WINDOW_SHOWN);
  if(!w){fprintf(stderr,"pencere: %s\n",SDL_GetError());return 1;}
  SDL_Renderer*r=SDL_CreateRenderer(w,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC); if(!r)r=SDL_CreateRenderer(w,-1,0);
  if(!r){fprintf(stderr,"cizici: %s\n",SDL_GetError());return 1;}
  SDL_ShowCursor(0); SDL_GetRendererOutputSize(r,&W,&H);
  SDL_Texture*tx=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,SCR,SCR);
  int z=(W<H?W:H)/SCR; if(z<1)z=1; SDL_Rect dst={(W-SCR*z)/2,(H-SCR*z)/2,SCR*z,SCR*z};

  SDL_AudioSpec a={0},got; a.freq=44100;a.format=AUDIO_S16SYS;a.channels=2;a.samples=512;a.callback=audio;
  dev=SDL_OpenAudioDevice(0,0,&a,&got,SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
  if(!dev)fprintf(stderr,"ses acilamadi: %s\n",SDL_GetError());
  core_init(dev?got.freq:44100);
  fprintf(stderr,"ekran %dx%d x%d  video=%s ses=%s %d Hz\n",W,H,z,SDL_GetCurrentVideoDriver(),dev?SDL_GetCurrentAudioDriver():"yok",dev?got.freq:0);
  fprintf(stderr,"%d WAV yuklendi\n",scan(p,0));
  library();
  if(dev)SDL_PauseAudioDevice(dev,0);

  int ax[2]={-1,-1},run=1; Uint32 last=SDL_GetTicks(),t0=last;
  while(run){ SDL_Event e; Uint32 fs=SDL_GetTicks();
    while(SDL_PollEvent(&e))switch(e.type){
      case SDL_QUIT:run=0;break;
      case SDL_JOYDEVICEADDED:if(e.jdevice.which<8){SDL_Joystick*j=SDL_JoystickOpen(e.jdevice.which);if(j){fprintf(stderr,"kumanda: %s\n",SDL_JoystickName(j));}}break;
      case SDL_JOYBUTTONDOWN:button(e.jbutton.button,1);break;
      case SDL_JOYBUTTONUP:button(e.jbutton.button,0);break;
      case SDL_JOYAXISMOTION:if(e.jaxis.axis<2){int i=e.jaxis.axis,x=e.jaxis.value,b=x<-20000?(i?B_UP:B_LEFT):x>20000?(i?B_DOWN:B_RIGHT):-1;
        if(b!=ax[i]){if(ax[i]>=0)button(ax[i],0);ax[i]=b;if(b>=0)button(b,1);}}break;
      case SDL_KEYDOWN:if(!e.key.repeat){if(e.key.keysym.sym==SDLK_ESCAPE)run=0;else button(keymap(e.key.keysym.sym),1);}break;
      case SDL_KEYUP:button(keymap(e.key.keysym.sym),0);break; }
    Uint32 now=SDL_GetTicks(); SDL_LockAudioDevice(dev); core_tick((int)(now-last)); u32*px=core_draw(); SDL_UnlockAudioDevice(dev); last=now;
    int code=store()>>8;
    if(code==REQ_EXPORT){int no=export_wav(dev?got.freq:44100);core_result(code,0,no);last=SDL_GetTicks();}
    else if(code==REQ_QUIT)run=0;
    SDL_UpdateTexture(tx,0,px,SCR*4); SDL_SetRenderDrawColor(r,0x26,0x23,0x2B,255); SDL_RenderClear(r); SDL_RenderCopy(r,tx,0,&dst); SDL_RenderPresent(r);
    if(maxMs&&now-t0>(Uint32)maxMs)run=0;
    Uint32 el=SDL_GetTicks()-fs; if(el<16)SDL_Delay(16-el);
  }
  SDL_LockAudioDevice(dev); core_commit(); SDL_UnlockAudioDevice(dev); store();
  if(dev)SDL_CloseAudioDevice(dev); SDL_DestroyRenderer(r); SDL_DestroyWindow(w); SDL_Quit(); return 0;
}
