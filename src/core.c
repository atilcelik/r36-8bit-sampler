#include "core.h"
#include "font.h"

#define TR 8
#define ST 16
#define PT 8
#define BASE 22050
#define POOL (24*1024*1024)
#define MAXS 512
#define NAME 24
#define TITLE 16
#define MAXLEN (BASE*10)
#define RD(f) ((int)((f)<0?(f)-0.5f:(f)+0.5f))

/* Turkce harfler ve isaretler (1..12) */
#define I_ "\001"
#define S_ "\002"
#define G_ "\003"
#define U_ "\004"
#define O_ "\005"
#define C_ "\006"
#define UP_ "\007"
#define DN_ "\010"
#define LF_ "\011"
#define RT_ "\012"
#define PL_ "\013"
#define SQ_ "\014"
static const u8 XF[13][8]={{0},
 {0x0C,0,0x1E,0x0C,0x0C,0x0C,0x1E,0},{0x1E,0x33,0x06,0x1C,0x33,0x1E,0x0C,0x06},
 {0x24,0x18,0x3C,0x66,0x03,0x73,0x66,0x7C},{0x33,0,0x33,0x33,0x33,0x33,0x3F,0},
 {0x33,0,0x1E,0x33,0x33,0x33,0x1E,0},{0x3C,0x66,0x03,0x03,0x66,0x3C,0x18,0x0C},
 {0x08,0x1C,0x3E,0x7F,0x1C,0x1C,0x1C,0},{0x1C,0x1C,0x1C,0x7F,0x3E,0x1C,0x08,0},
 {0x08,0x0C,0x7E,0x7F,0x7E,0x0C,0x08,0},{0x08,0x18,0x3F,0x7F,0x3F,0x18,0x08,0},
 {0x03,0x0F,0x3F,0x7F,0x3F,0x0F,0x03,0},{0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0}};

/* ---------------------------------------------------------------- durum */
typedef struct { char src[NAME]; i8 pitch; u8 rate,bits,decay,start,end,rev,vol,mute; } Track;
typedef struct { u8 on; i8 pitch; } Step;              /* on: 0 bos, 1 normal, 2 vurgu */
typedef struct { Step s[TR][ST]; } Pattern;
typedef struct {                                       /* hepsi tek bayt: dosyaya aynen yazilir */
  char magic[4]; u8 bpm,swing,song,master8,cur; u8 chain[16]; Track t[TR]; Pattern p[PT];
  char title[TITLE];                                   /* R8S2 ile eklendi */
} State;
#define OLDSIZE ((int)sizeof(State)-TITLE)
static State S;

typedef struct { char name[NAME]; const i8 *d; int len, rate; } Sample;
static i8 pool[POOL]; static int poolUsed;
static Sample smp[MAXS]; static int nsmp;
static int trkSmp[TR];

typedef struct { int on; const Sample *s; u32 a,b; u64 pos,inc; int rev; int hz,acc; float env,k,vol; int bits; float out; } Voice;
static Voice V[TR];
static int SR=44100;
static const int RATES[8]={2000,3000,4000,5500,8000,11025,16000,22050};
static float SEMI[97], DEC[17];

static int expSteps,expTail;
static int playing,rec,roll,step,playPat,chainPos,stepLeft,stepLen,skipT[TR],rollLeft;
static u32 held; static int repB=-1,repMs;
static int selUsed;
static int page=4,row,col,srow,grow,gcol,tcol,lrow,confirm;
static State lib[SONGS+1],trash; static u8 used[SONGS+1],pend[SONGS+1]; /* used 2: okunamayan dosya, dokunma */
static int naming; static char oldTitle[TITLE];       /* WAV yazmadan once ad sorma ekrani */
static int cur,trashed,lastPend,failMs;
static int flash[TR],msgMs,dirtyMs=-1,req;
static char msg[32];
static Pattern undo,clip; static int undoPat=-1,hasClip;
static i8 scope[SCR]; static int scopeW,scopeDiv;
static u32 fb[SCR*SCR];

/* ---------------------------------------------------------------- yardimci */
static int clampi(int v,int a,int b){return v<a?a:v>b?b:v;}
static float absf(float x){return x<0?-x:x;}
static void cpy(char*d,const char*s,int n){int i=0;for(;i<n-1&&s[i];i++)d[i]=s[i];for(;i<n;i++)d[i]=0;}
static int eq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void say(const char*m){cpy(msg,m,32);msgMs=1800;}
static void touch(void){dirtyMs=0;}
static void num(char*o,int v){char t[12];int n=0,i=0;if(v<0){o[i++]='-';v=-v;}do{t[n++]='0'+v%10;v/=10;}while(v);while(n)o[i++]=t[--n];o[i]=0;}
static int findS(const char*n){for(int i=0;i<nsmp;i++)if(eq(smp[i].name,n))return i;return -1;}
static void bind(void){for(int i=0;i<TR;i++)trkSmp[i]=findS(S.t[i].src);}

/* ---------------------------------------------------------------- hazir 8 bit sesler */
typedef struct { const char*n; int ms; int wave; float f0,f1,fd,ta,td; float nz,na,nd; int sp; } Syn;
/* wave: 0 yok, 1 ucgen(4 bit), 2 kare %50, 3 %25, 4 %12.5 | sp: 1 clap, 2 coin, 3 arpej, 4 zil */
static const Syn SY[]={
 {"KICK",260,1,230,44,.028f,1.f,.11f,8000,.25f,.004f,0},
 {"SNARE",200,1,230,150,.03f,.6f,.04f,9000,.8f,.06f,0},
 {"HIHAT",60,0,0,0,1,0,1,20000,.8f,.014f,0},
 {"CLAP",220,0,0,0,1,0,1,7000,.9f,.05f,1},
 {"BASS",600,3,65.41f,65.41f,1,.9f,.25f,0,0,1,0},
 {"SYNTH",700,4,130.81f,130.81f,1,.8f,.35f,0,0,1,0},
 {"LEAD",600,2,261.63f,261.63f,1,.7f,.22f,0,0,1,0},
 {"PLUCK",400,1,523.25f,523.25f,1,1.f,.1f,0,0,1,0},
 {"OHAT",320,0,0,0,1,0,1,20000,.7f,.09f,0},
 {"TOM",280,1,260,95,.06f,1.f,.1f,0,0,1,0},
 {"KICK2",180,2,320,40,.018f,.9f,.07f,0,0,1,0},
 {"SNARE2",150,4,420,180,.02f,.4f,.03f,4500,.9f,.045f,0},
 {"RIM",40,3,1700,900,.01f,.9f,.01f,0,0,1,0},
 {"COWBELL",260,2,540,540,1,.5f,.07f,0,0,1,4},
 {"CRASH",1200,0,0,0,1,0,1,13000,.8f,.35f,0},
 {"ZAP",240,3,3200,60,.045f,.8f,.12f,0,0,1,0},
 {"COIN",420,2,987.77f,987.77f,1,.7f,.14f,0,0,1,2},
 {"ARP",500,3,261.63f,261.63f,1,.7f,.25f,0,0,1,3},
};
#define NSY ((int)(sizeof SY/sizeof*SY))
static void synth(const Syn*y){
  int n=y->ms*BASE/1000; i8*d=pool+poolUsed;
  float ph=0,ph2=0,nc=0,fe=1,te=1,ne=1; u32 l=0x7fff; float nv=1;
  float kf=1-1/(y->fd*BASE),kt=1-1/(y->td*BASE),kn=1-1/(y->nd*BASE);
  if(y->f0==y->f1)kf=1;
  for(int i=0;i<n;i++){
    float f=y->f1+(y->f0-y->f1)*fe, v=0; int t=i*1000/BASE;
    if(y->sp==2&&t>70)f*=1.3348f;
    if(y->sp==3){static const float A[4]={1,1.2599f,1.4983f,2};f*=A[(t/30)%4];}
    ph+=f/BASE; if(ph>=1)ph-=1;
    switch(y->wave){
      case 1:{int q=(int)(ph*32);q=q<16?q:31-q;v=(q-7.5f)/7.5f;break;}
      case 2:v=ph<.5f?1:-1;break; case 3:v=ph<.25f?1:-1;break; case 4:v=ph<.125f?1:-1;break; }
    if(y->sp==4){ph2+=800.f/BASE;if(ph2>=1)ph2-=1;v+=ph2<.5f?1:-1;}
    v*=y->ta*((int)(te*15+.5f)/15.f);                  /* 16 basamakli ses zarfi, NES gibi */
    if(y->na>0){ nc+=y->nz/BASE; while(nc>=1){nc-=1;u32 b=(l^(l>>1))&1;l=(l>>1)|(b<<14);nv=(l&1)?1:-1;}
      float e=ne; if(y->sp==1&&t<36){int m=t%12;e=m<8?1-m*.1f:.1f;ne=1;}
      v+=nv*y->na*((int)(e*15+.5f)/15.f); }
    fe*=kf;te*=kt;ne*=kn;
    d[i]=(i8)clampi(RD(v*110),-127,127);
  }
  Sample*s=&smp[nsmp++]; cpy(s->name,y->n,NAME); s->d=d;s->len=n;s->rate=BASE; poolUsed+=n;
}

/* ---------------------------------------------------------------- WAV */
static u32 r32(const u8*p){return p[0]|p[1]<<8|p[2]<<16|(u32)p[3]<<24;}
static u32 r16(const u8*p){return p[0]|p[1]<<8;}
static float wavS(const u8*p,int fmt,int by){
  if(fmt==3){union{u32 u;float f;}c;c.u=r32(p);if((c.u&0x7f800000)==0x7f800000)return 0;return c.f<-4?-4:c.f>4?4:c.f;}
  if(by==1)return(p[0]-128)/128.f;
  if(by==2)return(i16)r16(p)/32768.f;
  if(by==3)return(int)(p[0]<<8|p[1]<<16|(u32)p[2]<<24)/2147483648.f;
  return(int)r32(p)/2147483648.f;
}
int core_add_wav(const char*name,const u8*d,int len){
  if(nsmp>=MAXS||len<12||r32(d)!=0x46464952||r32(d+8)!=0x45564157)return 0;
  int fmt=0,ch=0,by=0; u32 sr=0; const u8*data=0; u32 dl=0;
  for(u32 o=12;o+8<=(u32)len;){
    u32 id=r32(d+o),sz=r32(d+o+4); o+=8; u32 av=(u32)len-o; if(sz>av)sz=av;
    if(id==0x20746d66&&sz>=16){fmt=r16(d+o);ch=r16(d+o+2);sr=r32(d+o+4);by=r16(d+o+14)/8;if(fmt==0xFFFE&&sz>=26)fmt=r16(d+o+24);}
    else if(id==0x61746164){data=d+o;dl=sz;}
    if(sz==av)break; o+=sz+(sz&1);
  }
  if(!data||ch<1||ch>8||sr<1000||sr>192000||!((fmt==1&&by>=1&&by<=4)||(fmt==3&&by==4)))return 0;
  int fr=(int)(dl/(u32)(ch*by)); if(fr<1)return 0;
  int rate=sr>BASE?BASE:(int)sr; double ratio=(double)sr/rate;
  int n=(int)(fr/ratio); if(n<1)n=1; if(n>MAXLEN)n=MAXLEN; if(n>POOL-poolUsed)return 0;
  float peak=0,g=0; i8*o=pool+poolUsed;
  for(int pass=0;pass<2;pass++){
    for(int i=0;i<n;i++){
      int a=(int)(i*ratio),b=(int)((i+1)*ratio); if(b<=a)b=a+1; if(b>fr)b=fr; if(a>=b)a=b-1;
      float s=0; for(int k=a;k<b;k++)for(int c=0;c<ch;c++)s+=wavS(data+(k*ch+c)*by,fmt,by);
      s/=(b-a)*ch;
      if(!pass){if(absf(s)>peak)peak=absf(s);}else o[i]=(i8)clampi(RD(s*g),-127,127);
    }
    if(!pass)g=peak>.001f?127/peak:127;
  }
  char nm[NAME]; int k=0;
  for(;name[k]&&k<NAME-1;k++){char c=name[k];if(c=='.'&&(name[k+1]|32)=='w'&&(name[k+2]|32)=='a'&&(name[k+3]|32)=='v'&&!name[k+4])break;
    nm[k]=c>='a'&&c<='z'?c-32:(c<32||c>126)?'_':c;}
  if(!k)nm[k++]='_'; nm[k]=0;
  if(findS(nm)>=0){int z=k<NAME-2?k:NAME-3;for(int q=0;q<99;q++){nm[z]='0'+q/10;nm[z+1]='0'+q%10;nm[z+2]=0;if(findS(nm)<0)break;}if(findS(nm)>=0)return 0;}
  Sample*s=&smp[nsmp]; cpy(s->name,nm,NAME); s->d=o;s->len=n;s->rate=rate;
  nsmp++; poolUsed+=n; bind(); return 1;
}

/* ---------------------------------------------------------------- ses motoru */
static void trig(int t,int vel,int semi){
  int si=trkSmp[t]; flash[t]=140; if(si<0)return;
  Track*k=&S.t[t]; Voice*v=&V[t]; const Sample*s=&smp[si];
  u32 a=(u32)((u64)s->len*k->start/32),b=(u32)((u64)s->len*k->end/32); if(b<=a)b=a+1; if(b>(u32)s->len){b=s->len;a=b-1;}
  v->s=s;v->a=a;v->b=b;v->pos=0;v->rev=k->rev;
  v->inc=(u64)((double)s->rate/SR*SEMI[clampi(k->pitch+semi,-48,48)+48]*65536);
  v->hz=RATES[k->rate];v->acc=SR;v->env=1;v->k=k->decay>=16?1:1-1/(DEC[k->decay]*SR);
  v->vol=k->vol/15.f*(vel==2?1.f:.68f);v->bits=k->bits;v->out=0;v->on=1;
}
static void advancePattern(void){
  if(!S.song){playPat=S.cur;return;}
  for(int i=0;i<16;i++){chainPos=(chainPos+1)&15;if(S.chain[chainPos]<PT){playPat=S.chain[chainPos];return;}}
  playPat=S.cur;
}
static void stepSize(void){
  float two=60.f*SR/(S.bpm*2); float e=two*S.swing/100; stepLen=(int)((step&1)?two-e:e); stepLeft=stepLen;
}
static const int PADT[B_COUNT]={6,1,7,4,-1,-1,-1,-1,3,0,2,5,-1,-1};
/* nota modu: tuslar kalindan inceye do minor pentatonik */
static const i8 NOTE[B_COUNT]={12,17,15,10,0,0,0,0,5,3,0,7,0,0};
static int noteT;                                       /* 0: 8 enstruman, 4..7: o kanalin notalari */
static int padHit(int b,int*t,int*semi){ if(PADT[b]<0)return 0; *t=noteT?noteT:PADT[b]; *semi=noteT?NOTE[b]:0; return 1; }
static int padHeld(int*semi){int m=0,t,n;for(int i=0;i<TR;i++)semi[i]=0;
  if(page==1&&!(held>>B_SELECT&1))for(int b=0;b<B_COUNT;b++)if((held>>b&1)&&padHit(b,&t,&n)){m|=1<<t;semi[t]=n;}return m;}
static void doStep(void){
  int sm[TR],ph=roll?padHeld(sm):0;
  for(int t=0;t<TR;t++){
    Step*s=&S.p[playPat].s[t][step];
    if(ph>>t&1){ if(rec){s->on=1;s->pitch=sm[t];touch();} trig(t,1,sm[t]); skipT[t]=0; continue; }
    if(skipT[t]){skipT[t]=0;continue;}
    if(s->on&&!S.t[t].mute)trig(t,s->on,s->pitch);
  }
}
static void play(int on){
  playing=on; rec=on?rec:0; for(int t=0;t<TR;t++)skipT[t]=0;
  if(on){step=0;chainPos=15;advancePattern();stepSize();doStep();}
}
void core_render(i16*out,int n){
  for(int i=0;i<n;i++){
    if(playing){ if(--stepLeft<=0){if(expSteps&&!--expSteps){playing=0;goto mix;}step=(step+1)%ST;if(!step)advancePattern();stepSize();doStep();} }
    else if(roll){ if(--rollLeft<=0){rollLeft=15*SR/S.bpm;int sm[TR],m=padHeld(sm);for(int t=0;t<TR;t++)if(m>>t&1)trig(t,1,sm[t]);} }
    mix:; float mix=0;
    for(int t=0;t<TR;t++){ Voice*v=&V[t]; if(!v->on)continue;
      v->acc+=v->hz;
      if(v->acc>=SR){ v->acc%=SR; u32 p=(u32)(v->pos>>16);
        if(p>=v->b-v->a||v->env<.004f){v->on=0;continue;}
        float x=v->s->d[v->rev?v->b-1-p:v->a+p]/127.f*v->env;
        if(v->bits==1)x=x>.12f?.7f:x<-.12f?-.7f:0;
        else{float q=(float)(1<<(v->bits-1));x=RD(x*q)/q;}
        v->out=x*v->vol; }
      v->pos+=v->inc; v->env*=v->k; mix+=v->out; }
    mix*=.55f; if(mix>1)mix=1; if(mix<-1)mix=-1;
    if(S.master8)mix=RD(mix*127)/127.f;
    out[i]=(i16)(mix*32000);
    if(++scopeDiv>=SR/11025){scopeDiv=0;scope[scopeW]=(i8)(mix*127);scopeW=(scopeW+1)%SCR;}
  }
}

void core_export_start(void){
  play(0);roll=0;for(int t=0;t<TR;t++)V[t].on=0;
  int n=0;for(int i=0;i<16;i++)n+=S.chain[i]<PT; if(!S.song)n=4; if(!n)n=1;
  expSteps=n*ST;expTail=5*SR;play(1);
}
int core_export(i16*out,int n){
  int on=0;for(int t=0;t<TR;t++)on|=V[t].on;
  if(!playing&&(!on||expTail<=0)){expSteps=0;play(0);for(int t=0;t<TR;t++)V[t].on=0;return 0;}
  if(!playing)expTail-=n;
  core_render(out,n);return n;
}

/* ---------------------------------------------------------------- kayit */
u8*core_state(void){return(u8*)&S;}
int core_state_size(void){return sizeof S;}
static int parse(State*o,const u8*d,int len){
  if(len<4||d[0]!='R'||d[1]!='8'||d[2]!='S')return 0;
  if(!((d[3]=='1'&&len==OLDSIZE)||(d[3]=='2'&&len==(int)sizeof S)))return 0;
  for(int i=0;i<(int)sizeof S;i++)((u8*)o)[i]=i<len?d[i]:0;
  o->magic[3]='2';
  o->bpm=clampi(o->bpm,40,240);o->swing=clampi(o->swing,50,75);o->song=!!o->song;o->master8=!!o->master8;o->cur&=7;
  for(int i=0;i<16;i++)if(o->chain[i]>=PT)o->chain[i]=255;
  for(int t=0;t<TR;t++){Track*k=&o->t[t];k->src[NAME-1]=0;k->pitch=clampi(k->pitch,-24,24);k->rate=clampi(k->rate,0,7);k->bits=clampi(k->bits,1,8);
    k->decay=clampi(k->decay,1,16);k->start=clampi(k->start,0,31);k->end=clampi(k->end,k->start+1,32);k->rev=!!k->rev;k->vol=clampi(k->vol,0,15);k->mute=!!k->mute;}
  for(int p=0;p<PT;p++)for(int t=0;t<TR;t++)for(int i=0;i<ST;i++){Step*s=&o->p[p].s[t][i];if(s->on>2)s->on=0;s->pitch=clampi(s->pitch,-24,24);}
  o->title[TITLE-1]=0;for(int i=0;i<TITLE-1;i++){u8 x=o->title[i];if(x&&x>6&&(x<32||x>126))o->title[i]='_';}
  return 1;
}
static void setState(const State*s){
  play(0);for(int t=0;t<TR;t++)V[t].on=0;
  S=*s;undoPat=-1;dirtyMs=-1;bind();
}
int core_load_state(const u8*d,int len){static State t;if(!parse(&t,d,len))return 0;setState(&t);return 1;}

/* ---------------------------------------------------------------- sarki listesi */
#include "demos.h"
static void num3(char*o,const char*pre,int v){int n=0;for(;pre[n];n++)o[n]=pre[n];num(o+n,v);}
static int freeSlot(void){for(int i=1;i<=SONGS;i++)if(!used[i])return i;return 0;}
static int putSong(const State*s){int i=freeSlot();if(!i){say("L" I_ "STE DOLU");return 0;}lib[i]=*s;used[i]=1;pend[i]=1;return i;}
void core_commit(void){if(dirtyMs<0||!cur)return;dirtyMs=-1;lib[cur]=S;used[cur]=1;pend[cur]=1;}
static int rows(int*o){int n=0;for(int i=1;i<=SONGS;i++)if(used[i]==1)o[n++]=i;return n;}
static void cursorTo(int slot){int l[SONGS],n=rows(l);for(int i=0;i<n;i++)if(l[i]==slot)lrow=i+1;}
static void openSong(int slot){core_commit();cur=slot;lastPend=1;setState(&lib[slot]);cursorTo(slot);}
static int demoMissing(int d){State*t=&demoTmp;demo(t,d);for(int i=1;i<=SONGS;i++)if(used[i]==1&&eq(lib[i].title,t->title))return 0;return 1;}
static int addDemos(void){int n=0;for(int d=0;d<NDEMO;d++)if(demoMissing(d)){if(!putSong(&demoTmp))break;n++;}return n;}
static int anyMissing(void){for(int d=0;d<NDEMO;d++)if(demoMissing(d))return 1;return 0;}
static int missing;                                     /* hazir ritimlerden eksik var mi */
static void newSong(void){static State t;blank(&t);int i=freeSlot();num3(t.title,S_ "ARKI ",i);i=putSong(&t);if(i){openSong(i);say("YEN" I_ " " S_ "ARKI");}}
static void restoreSong(void){if(!trashed)say("S" I_ "L" I_ "NEN YOK");else if(putSong(&trash)){trashed=0;for(int i=SONGS;i;i--)if(used[i]==1&&pend[i]==1&&eq(lib[i].title,trash.title)){cursorTo(i);break;}missing=anyMissing();say("GER" I_ " GELD" I_);}}
/* imlecteki sarkiyi ac; acildiysa 1 */
static int openRow(int start){
  int l[SONGS],n=rows(l); if(lrow<1||lrow>n||l[lrow-1]==cur)return 0;
  int was=playing; openSong(l[lrow-1]); if(start||was)play(1); return 1;
}
static void pageList(int b){
  int l[SONGS],n=rows(l),tot=n+1+missing,c=confirm; confirm=0;
  if(b==B_UP)lrow=(lrow+tot-1)%tot; if(b==B_DOWN)lrow=(lrow+1)%tot;
  if(b==B_L2)lrow=clampi(lrow-8,0,tot-1); if(b==B_R2)lrow=clampi(lrow+8,0,tot-1);
  if(b==B_A){
    if(!lrow)newSong();
    else if(lrow>n){addDemos();missing=anyMissing();cursorTo(cur);say("HAZIRLAR EKLEND" I_);}
    else if(!openRow(0))page=0;                         /* zaten acik: ritim sayfasina gec */
  }
  if(lrow<1||lrow>n)return;
  int s=l[lrow-1];
  if(b==B_X){core_commit();static State t;t=lib[s];int i=freeSlot();num3(t.title,S_ "ARKI ",i);i=putSong(&t);if(i){openSong(i);say("KOPYALANDI");}}
  if(b==B_Y){
    if(!c){confirm=1;say("S" I_ "LMEK " I_ C_ I_ "N TEKRAR Y");return;}
    core_commit();trash=lib[s];trashed=1;used[s]=0;pend[s]=2;missing=anyMissing();
    if(s==cur){cur=0;dirtyMs=-1;if(n==1)newSong();else openSong(l[lrow<n?lrow:lrow-2]);}
    else {n=rows(l);if(lrow>n)lrow=n;}
    say("S" I_ "L" I_ "ND" I_);
  }
}
int core_song_add(int i,const u8*d,int len){if(i<1||i>SONGS)return 0;used[i]=parse(&lib[i],d,len)?1:2;
  if(used[i]==1&&!lib[i].title[0])num3(lib[i].title,S_ "ARKI ",i);return used[i]==1;}
static int same(const State*a,const State*b,int n){for(int k=0;k<n;k++)if(((const u8*)a)[k]!=((const u8*)b)[k])return 0;return 1;}
void core_boot(int last,const u8*old,int len){
  if(!last){                                            /* ilk acilis: hazirlar basa, kisinin sarkilari arkaya */
    static State mine[SONGS+1],t; int m=0,o=0;
    for(int i=1;i<=SONGS;i++)if(used[i]==1){mine[m++]=lib[i];used[i]=0;pend[i]=2;}
    if(old&&parse(&t,old,len)){mine[m]=t;o=-1;for(int k=0;k<m;k++)if(same(&t,&mine[k],OLDSIZE))o=k;
      if(o<0){o=m;num3(mine[m].title,S_ "ARKI ",m+1);m++;}}
    else o=-1;
    addDemos(); last=0;
    for(int k=0;k<m;k++){int dup=0;for(int i=1;i<=SONGS&&!dup;i++)if(used[i]==1&&same(&lib[i],&mine[k],sizeof S))dup=i;
      if(!dup)dup=putSong(&mine[k]); if(k==o)last=dup;}
  }
  missing=anyMissing();
  if(last<1||last>SONGS||used[last]!=1){int l[SONGS];last=rows(l)?l[0]:0;}
  dirtyMs=-1;cur=0; if(last)openSong(last);else newSong();
  msgMs=0;
}
int core_page(void){return page;}
const u8*core_song(int i){return(const u8*)&lib[i];}
void core_result(int r,int i,int ok){
  if(r==REQ_EXPORT){if(ok>0){char m[32];cpy(m,S.title,TITLE);int k=0;while(m[k])k++;if(ok>1){m[k++]=' ';num(m+k,ok);while(m[k])k++;}cpy(m+k," YAZILDI",32-k);say(m);msgMs=4000;}else say("WAV YAZILAMADI!");}
  else if(!ok){say("KAYDED" I_ "LEMED" I_ "!");failMs=5000;if(r==REQ_LAST)lastPend=1;else if(!pend[i])pend[i]=r==REQ_WRITE?1:2;}
}
int core_poll(void){
  if(failMs<=0){
    for(int i=SONGS;i;i--)if(pend[i]){int k=pend[i];pend[i]=0;return(k==1?REQ_WRITE:REQ_REMOVE)<<8|i;}
    if(lastPend){lastPend=0;return REQ_LAST<<8|cur;}
  }
  int r=req;req=0;return r;
}

/* ---------------------------------------------------------------- tuslar */
static void snap(void){undo=S.p[S.cur];undoPat=S.cur;}
static void combo(int b){
  if(page==4&&(b==B_X||b==B_Y||b==B_B))return;
  if(page==4&&b==B_A){restoreSong();return;}
  switch(b){
    case B_UP:case B_DOWN:S.bpm=clampi(S.bpm+(b==B_UP?1:-1),40,240);touch();break;
    case B_LEFT:case B_RIGHT:S.swing=clampi(S.swing+(b==B_RIGHT?1:-1),50,75);touch();break;
    case B_X:clip=S.p[S.cur];hasClip=1;say("DESEN KOPYALANDI");break;
    case B_Y:if(hasClip){snap();S.p[S.cur]=clip;touch();say("YAPI" S_ "TIRILDI");}else say("KOPYA YOK");break;
    case B_B:snap();for(int t=0;t<TR;t++)for(int i=0;i<ST;i++){S.p[S.cur].s[t][i].on=0;S.p[S.cur].s[t][i].pitch=0;}touch();say("DESEN TEM" I_ "ZLEND" I_);break;
    case B_A:if(undoPat>=0){S.cur=undoPat;Pattern p=S.p[S.cur];S.p[S.cur]=undo;undo=p;touch();say("GER" I_ " ALINDI");}break;
    case B_START:core_commit();req=REQ_QUIT<<8;break;
  }
}
static void pageSeq(int b){
  Step*s=&S.p[S.cur].s[row][col]; int x=held>>B_X&1;
  if(x&&(b==B_UP||b==B_DOWN)){if(s->on){s->pitch=clampi(s->pitch+(b==B_UP?1:-1),-24,24);trig(row,s->on,s->pitch);touch();}return;}
  switch(b){
    case B_UP:row=(row+TR-1)%TR;break; case B_DOWN:row=(row+1)%TR;break;
    case B_LEFT:col=(col+ST-1)%ST;break; case B_RIGHT:col=(col+1)%ST;break;
    case B_A:snap();s->on=!s->on;s->pitch=0;if(s->on&&!playing)trig(row,1,0);touch();break;
    case B_B:snap();s->on=s->on==2?1:2;if(!playing)trig(row,s->on,s->pitch);touch();break;
    case B_X:trig(row,s->on?s->on:1,s->on?s->pitch:0);break;
    case B_Y:S.t[row].mute^=1;touch();break;
    case B_L2:S.cur=(S.cur+PT-1)%PT;touch();break; case B_R2:S.cur=(S.cur+1)%PT;touch();break;
  }
}
static void pagePad(int b){
  if(b==B_L2){rec=!rec;if(rec){snap();if(!playing)play(1);}return;}
  if(b==B_R2){roll=1;rollLeft=0;return;}
  int t,n; if(!padHit(b,&t,&n))return; row=t; trig(t,2,n);
  if(rec&&playing){int late=stepLeft<stepLen/2; int i=(step+late)%ST,p=playPat;
    Step*s=&S.p[p].s[t][i]; s->on=2;s->pitch=n; if(late)skipT[t]=1; touch();}
}
static void pageSnd(int b){
  Track*k=&S.t[row]; int d=b==B_RIGHT?1:b==B_LEFT?-1:0;
  if(b==B_L2||b==B_R2){row=(row+(b==B_R2?1:TR-1))%TR;return;}
  if(b==B_UP){srow=(srow+8)%9;return;} if(b==B_DOWN){srow=(srow+1)%9;return;}
  if(b==B_Y){k->mute^=1;touch();return;}
  if(b==B_A||b==B_X){trig(row,2,0);return;}
  int z=b==B_B; if(!d&&!z)return;
  switch(srow){
    case 0:if(d){int i=trkSmp[row];i=i<0?0:(i+d+nsmp)%nsmp;cpy(k->src,smp[i].name,NAME);bind();}break;
    case 1:k->pitch=z?0:clampi(k->pitch+d,-24,24);break;
    case 2:k->rate=z?5:clampi(k->rate+d,0,7);break;
    case 3:k->bits=z?8:clampi(k->bits+d,1,8);break;
    case 4:k->decay=z?16:clampi(k->decay+d,1,16);break;
    case 5:k->start=z?0:clampi(k->start+d,0,k->end-1);break;
    case 6:k->end=z?32:clampi(k->end+d,k->start+1,32);break;
    case 7:k->rev=z?0:!k->rev;break;
    case 8:k->vol=z?12:clampi(k->vol+d,0,15);break;
  }
  touch(); if(!playing)trig(row,2,0);
}
static const char ABC[]=" ABC" C_ "DEFG" G_ "HI" I_ "JKLMNO" O_ "PQRS" S_ "TU" U_ "VWXYZ0123456789-";
static void editTitle(int d){
  int n=0;while(S.title[n])n++; while(n<=tcol)S.title[n++]=' '; S.title[n]=0;
  int k=0,z=sizeof ABC-1;while(k<z&&ABC[k]!=S.title[tcol])k++; if(k==z)k=0;
  S.title[tcol]=ABC[(k+d+z)%z];
  while(n&&S.title[n-1]==' ')S.title[--n]=0; touch();
}
static void pressName(int b){
  int n=0;while(S.title[n])n++;
  switch(b){
    case B_LEFT:case B_RIGHT:tcol=(tcol+(b==B_RIGHT?1:13))%14;break;
    case B_UP:case B_DOWN:editTitle(b==B_UP?1:-1);break;
    case B_X:if(tcol<n){for(int i=tcol;i<n;i++)S.title[i]=S.title[i+1];while(--n>0&&S.title[n-1]==' ')S.title[n-1]=0;touch();}break;
    case B_B:cpy(S.title,oldTitle,TITLE);naming=0;touch();break;
    case B_A:if(!S.title[0])num3(S.title,S_ "ARKI ",cur);naming=0;touch();core_commit();req=REQ_EXPORT<<8;break;
  }
}
void core_wav_name(char o[32]){
  static const char T[]="?ISGUOC"; int n=0;
  for(int i=0;S.title[i]&&i<TITLE-1;i++){u8 c=S.title[i];if(c<7)c=T[c];
    o[n++]=(c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c==' '||c=='-'?c:'_';}
  while(n&&o[n-1]==' ')n--;
  int k=0;while(k<n&&o[k]==' ')k++; for(int i=k;i<n;i++)o[i-k]=o[i]; n-=k;
  if(!n){const char*d="SARKI";for(;d[n];n++)o[n]=d[n];} o[n]=0;
}
static void pageSong(int b){
  int d=b==B_RIGHT?1:b==B_LEFT?-1:0;
  if(b==B_UP){grow=(grow+5)%6;return;} if(b==B_DOWN){grow=(grow+1)%6;return;}
  switch(grow){
    case 0:if(d)tcol=(tcol+d+14)%14;else if(b==B_A||b==B_B)editTitle(b==B_A?1:-1);break;
    case 1:if(d||b==B_A){S.song^=1;chainPos=15;touch();}break;
    case 2:if(d)gcol=(gcol+d+16)&15;
      else if(b==B_A){u8*x=&S.chain[gcol];*x=*x>=PT?0:(*x+1)%PT;touch();}
      else if(b==B_B){S.chain[gcol]=255;touch();}break;
    case 3:if(d||b==B_A){S.master8^=1;touch();}break;
    case 4:if(b==B_A){cpy(oldTitle,S.title,TITLE);naming=1;tcol=0;}break;
    case 5:if(b==B_A){core_commit();req=REQ_QUIT<<8;}break;
  }
}
static void press(int b){
  if(naming){pressName(b);return;}
  if(b==B_SELECT){selUsed=0;return;}
  if(held>>B_SELECT&1){selUsed=1;combo(b);return;}
  if(b==B_START){if(page==4&&openRow(1))return;play(!playing);return;}
  if(b==B_L1||b==B_R1){page=(page+(b==B_R1?1:4))%5;roll=0;confirm=0;return;}
  if(page==0)pageSeq(b);else if(page==1)pagePad(b);else if(page==2)pageSnd(b);else if(page==3)pageSong(b);else pageList(b);
}
void core_button(int b,int down){
  if(b<0||b>=B_COUNT)return;
  if(!down){held&=~(1u<<b);if(b==B_R2)roll=0;if(b==B_SELECT&&page==1&&!selUsed)noteT=noteT==0?4:noteT==7?0:noteT+1;if(repB==b)repB=-1;return;}
  if(held>>b&1)return;
  held|=1u<<b; press(b);
  if(b>=B_UP&&b<=B_RIGHT&&(page!=1||(held>>B_SELECT&1))){repB=b;repMs=380;}
  if((b==B_A||b==B_B)&&page==3&&grow==0&&!(held>>B_SELECT&1)){repB=b;repMs=380;}
}
void core_tick(int ms){
  if(repB>=0&&(repMs-=ms)<=0){repMs=80;if(page==1&&!(held>>B_SELECT&1))repB=-1;else press(repB);}
  if(msgMs>0)msgMs-=ms;
  for(int t=0;t<TR;t++)if(flash[t]>0)flash[t]-=ms;
  if(dirtyMs>=0&&(dirtyMs+=ms)>3000)core_commit();
  if(failMs>0)failMs-=ms;
}

/* ---------------------------------------------------------------- ekran */
#define BG 0xFFCFC8B6u
#define INK 0xFF26232Bu
#define DIM 0xFF8F8878u
#define CELL 0xFFB9B19Du
#define CEL2 0xFFABA38Eu
#define RED 0xFFE2402Au
#define YEL 0xFFF4C13Du
#define WHT 0xFFFBF7ECu
static const u32 TC[TR]={0xFFE2402A,0xFFE8872A,0xFFD9A900,0xFF5B8C2A,0xFF16807A,0xFF2B62B8,0xFF7446A8,0xFFC23A7E};
static void rect(int x,int y,int w,int h,u32 c){for(int j=y<0?0:y;j<y+h&&j<SCR;j++)for(int i=x<0?0:x;i<x+w&&i<SCR;i++)fb[j*SCR+i]=c;}
static void box(int x,int y,int w,int h,u32 c){rect(x,y,w,1,c);rect(x,y+h-1,w,1,c);rect(x,y,1,h,c);rect(x+w-1,y,1,h,c);}
static int slen(const char*s){int n=0;while(s[n])n++;return n;}
static int adv=8;
static void textn(int x,int y,const char*s,u32 c,int max){
  for(;*s&&max--;s++,x+=adv){u8 k=*s;const u8*g=k<13?XF[k]:k>=32&&k<127?FONT[k-32]:FONT['?'-32];
    for(int j=0;j<8;j++)for(int i=0;i<8;i++)if(g[j]>>i&1){int X=x+i,Y=y+j;if(X>=0&&X<SCR&&Y>=0&&Y<SCR)fb[Y*SCR+X]=c;}}
}
static void text(int x,int y,const char*s,u32 c){textn(x,y,s,c,40);}
static void textc(int x,int y,const char*s,u32 c){text(x-slen(s)*4,y,s,c);}
static const char*const NN[12]={"DO","DO#","RE","RE#","M" I_,"FA","FA#","SOL","SOL#","LA","LA#","S" I_};
static const char*note(int p){return NN[(p+48)%12];}
static void drawScope(int y,int h){
  rect(4,y,232,h,INK);
  for(int i=0;i<232;i++){int v=scope[(scopeW+8+i)%SCR]*(h/2-2)/127; int m=y+h/2; rect(4+i,v<0?m+v:m,1,(v<0?-v:v)+1,YEL);}
}
static void hints(const char*a,const char*b){text(4,218,a,INK);text(4,229,b,INK);}
static void draw0(void){
  int lit=playing&&playPat==S.cur;
  for(int t=0;t<TR;t++){ int y=38+t*17; Track*k=&S.t[t];
    if(t==row)rect(0,y-1,44,16,INK);
    textn(2,y+3,k->src,k->mute?DIM:t==row?WHT:INK,5);
    if(flash[t]>0)rect(42,y+1,2,12,TC[t]);
    for(int i=0;i<ST;i++){ int x=47+i*11+(i/4)*4; Step*s=&S.p[S.cur].s[t][i];
      rect(x,y,9,14,lit&&i==step?WHT:(i/4)&1?CEL2:CELL);
      if(s->on){u32 c=k->mute?DIM:TC[t]; if(s->on==2)rect(x,y,9,14,c);else rect(x+1,y+4,7,9,c);
        if(s->on==2)rect(x+3,y+3,3,3,WHT);
        if(s->pitch>0)rect(x+2,y+10,5,1,WHT);if(s->pitch<0)rect(x+2,y+12,5,1,INK);}
      if(t==row&&i==col){box(x-1,y-1,11,16,INK);box(x-2,y-2,13,18,INK);}
    }}
  drawScope(178,34);
  Step*c=&S.p[S.cur].s[row][col];
  if((held>>B_X&1)&&c->on){char n[8];num(n,c->pitch);rect(4,178,232,34,INK);text(12,191,"NOTA " UP_ DN_,WHT);text(92,191,note(c->pitch),YEL);text(140,191,n,DIM);}
  hints("A YAZ B VURGU Y SUS","X+" UP_ DN_ " NOTA  L2/R2 DESEN");
}
static void pad(int x,int y,int b,const char*g){
  int t=0,n=0; padHit(b,&t,&n); int on=noteT?(held>>b&1):flash[t]>0; u32 c=TC[t]; const char*nm=noteT?note(n):S.t[t].src; int d=on?2:0;
  rect(x+2,y+3,38,38,INK); rect(x,y+d,38,38,on?WHT:c);
  text(x+4,y+4+d,g,on?c:WHT); adv=7;textn(x+2,y+26+d,nm,on?INK:WHT,5);adv=8;
}
static void draw1(void){
  pad(39,38,B_UP,UP_);pad(0+1,78,B_LEFT,LF_);pad(77,78,B_RIGHT,RT_);pad(39,118,B_DOWN,DN_);
  pad(161,38,B_X,"X");pad(123,78,B_Y,"Y");pad(199,78,B_A,"A");pad(161,118,B_B,"B");
  int p=playing?playPat:S.cur;
  for(int i=0;i<ST;i++){int x=6+i*14+(i/4)*2;rect(x,166,12,20,playing&&i==step?WHT:CELL);
    for(int t=0;t<TR;t++)if(S.p[p].s[t][i].on)rect(x+1,167+t*2+(t/4),10,2,TC[t]);}
  if(rec){rect(4,194,232,16,RED);textc(120,198,"KAYITTA",WHT);}
  else {rect(4,194,232,16,INK);textc(120,198,"L2: KAYDA BA" S_ "LA",WHT);}
  if(noteT){textc(120,48,"NOTA",INK);textn(100,60,S.t[noteT].src,TC[noteT],5);}
  hints("SELECT: PAD / NOTA","R2 BASILI: SER" I_ " VURU" S_);
}
static void draw2(void){
  static const char*N[9]={"KAYNAK","PERDE",O_ "RNEK HZ","B" I_ "T","S" U_ "RE","BA" S_ "LANGI" C_,"B" I_ "T" I_ S_,"TERS","SES"};
  Track*k=&S.t[row]; int si=trkSmp[row]; char b[NAME+2];
  rect(4,34,232,58,INK);
  if(si>=0){const Sample*s=&smp[si];float q=(float)(1<<(k->bits-1));
    for(int i=0;i<232;i++){int a=(int)((u64)s->len*i/232),e=(int)((u64)s->len*(i+1)/232),lo=0,hi=0,sk=(e-a)/64+1;
      for(int j=a;j<e||j==a;j+=sk){int v=s->d[j];if(v<lo)lo=v;if(v>hi)hi=v;}
      if(k->bits<8){lo=RD(lo/127.f*q)*127/(int)q;hi=RD(hi/127.f*q)*127/(int)q;}
      int in=i>=k->start*232/32&&i<k->end*232/32; int y0=63-hi*26/127,y1=63-lo*26/127; rect(4+i,y0,1,y1-y0+1,in?TC[row]:0xFF55505Eu);}
    if(V[row].on&&V[row].s==s){u32 p=(u32)(V[row].pos>>16);p=V[row].rev?V[row].b-1-p:V[row].a+p;rect(4+(int)((u64)p*232/s->len),34,1,58,WHT);}
  } else textc(120,59,"SES DOSYASI YOK",WHT);
  for(int i=0;i<9;i++){int y=96+i*13;
    if(i==srow)rect(4,y,232,12,INK); u32 c=i==srow?WHT:INK; text(8,y+2,N[i],c);
    int bar=-1,mx=1; b[0]=0;
    switch(i){case 0:cpy(b,k->src,NAME);b[19]=0;break; case 1:num(b,k->pitch);break; case 2:num(b,RATES[k->rate]);break;
      case 3:num(b,k->bits);bar=k->bits;mx=8;break; case 4:num(b,k->decay);bar=k->decay;mx=16;break; case 5:num(b,k->start);bar=k->start;mx=32;break;
      case 6:num(b,k->end);bar=k->end;mx=32;break; case 7:cpy(b,k->rev?"A" C_ "IK":"KAPALI",8);break; case 8:num(b,k->vol);bar=k->vol;mx=15;break;}
    if(i==0){int n=slen(b);text(232-n*8,y+2,b,i==srow?YEL:INK);}
    else{text(96,y+2,b,i==srow?YEL:INK); if(bar>=0){rect(136,y+4,96,4,i==srow?DIM:CELL);rect(136,y+4,96*bar/mx,4,TC[row]);}}
  }
  hints(LF_ RT_ " DE" G_ "I" S_ "T" I_ "R A D" I_ "NLE B SIFIR","L2/R2 KANAL");
}
static void draw3(void){
  static const char*N[6]={"AD","MOD","Z" I_ "NC" I_ "R","8 B" I_ "T " C_ "IKI" S_,"WAV YAP",C_ "IKI" S_};
  int y=40;
  for(int i=0;i<6;i++){ int h=i==2?60:22;
    if(i==grow)rect(4,y-5,232,h-2,INK); u32 c=i==grow?WHT:INK,e=i==grow?YEL:INK; text(8,y,N[i],c);
    if(i==0){text(112,y,S.title,e);if(i==grow)rect(112+tcol*8,y+9,7,2,RED);}
    if(i==1)text(112,y,S.song?S_ "ARKI":"TEK DESEN",e);
    if(i==2)for(int j=0;j<16;j++){int x=10+(j&7)*28,Y=y+12+(j>>3)*20,on=S.chain[j]<PT;
      rect(x,Y,24,17,playing&&S.song&&j==chainPos?RED:on?YEL:CELL); if(on){char g[2]={(char)('A'+S.chain[j]),0};text(x+8,Y+5,g,INK);}
      if(i==grow&&j==gcol){box(x-2,Y-2,28,21,WHT);}}
    if(i==3)text(112,y,S.master8?"A" C_ "IK":"KAPALI",e);
    if(i==4)text(112,y,S.song?"Z" I_ "NC" I_ "R":"DESEN X4",e);
    y+=h;}
  hints(grow==0?LF_ RT_ " YER  A " I_ "LER" I_ " B GER" I_ " HARF":grow==2?LF_ RT_ " SE" C_ "  A DESEN  B S" I_ "L":UP_ DN_ " SE" C_ "  A/" LF_ RT_ " DE" G_ "I" S_ "T" I_ "R",
        S.song?"START: Z" I_ "NC" I_ "R" I_ " " C_ "AL":"START: DESEN" I_ " " C_ "AL");
}
static void draw4(void){
  int l[SONGS],n=rows(l),tot=n+1+missing,top=clampi(lrow-5,0,tot>12?tot-12:0); char b[8];
  for(int k=0;k<12&&top+k<tot;k++){ int i=top+k,y=34+k*15,on=i==lrow; u32 c=on?WHT:INK;
    if(on)rect(0,y-1,SCR,15,INK);
    if(i==0)text(8,y+3,"+ YEN" I_ " " S_ "ARKI",on?YEL:RED);
    else if(i>n)text(8,y+3,"HAZIR R" I_ "T" I_ "MLER" I_ " GET" I_ "R",on?YEL:RED);
    else{ const State*s=l[i-1]==cur?&S:&lib[l[i-1]];
      rect(4,y+1,20,11,l[i-1]==cur?RED:TC[(l[i-1]-1)%TR]); if(l[i-1]==cur)text(10,y+3,playing?PL_:SQ_,WHT);else{num(b,i);text(14-slen(b)*4,y+3,b,WHT);}
      text(30,y+3,s->title,c); num(b,s->bpm);text(232-slen(b)*8,y+3,b,on?YEL:DIM); } }
  if(top+12<tot)rect(112,214,16,2,RED);
  hints("A A" C_ "  X KOPYALA  Y S" I_ "L","START " C_ "AL  L1/R1 SAYFA");
}
u32*core_draw(void){
  static const char*P[5]={"L" I_ "STE","R" I_ "T" I_ "M","PAD","SES",S_ "ARKI"}; char b[8];
  rect(0,0,SCR,SCR,BG); rect(0,0,SCR,13,INK);
  for(int i=0;i<5;i++){int on=i==(page+1)%5;if(on)rect(i*48,0,48,14,BG);textc(i*48+24,3,P[i],on?INK:DIM);}
  char g[2]={(char)('A'+S.cur),0};
  if(page==2){char n[2]={(char)('1'+row),0};text(4,20,"KANAL",INK);text(52,20,n,TC[row]);if(S.t[row].mute)text(68,20,"SUSTU",RED);}
  else if(page==4){text(4,20,S_ "ARKI L" I_ "STES" I_,INK);}
  else{text(4,20,"DESEN",INK);rect(48,17,13,13,RED);text(51,20,g,WHT);
    if(playing&&playPat!=S.cur){char q[3]={11,(char)('A'+playPat),0};text(68,20,q,RED);}}
  num(b,S.bpm);text(116,20,b,INK);text(144,20,"BPM",DIM); text(176,20,"%",DIM);num(b,S.swing);text(184,20,b,INK);
  text(218,20,playing?PL_:SQ_,playing?RED:DIM);
  if(page==0)draw0();else if(page==1)draw1();else if(page==2)draw2();else if(page==3)draw3();else draw4();
  if(naming);
  else if((held>>B_SELECT&1)&&page==4){rect(0,176,SCR,64,INK);text(6,181,UP_ DN_ " TEMPO    " LF_ RT_ " SWING",WHT);
    text(6,202,"A  S" I_ "L" I_ "NEN" I_ " GER" I_ " GET" I_ "R",trashed?WHT:DIM);text(6,223,"START  KAYDET VE " C_ "IK",YEL);}
  else if(held>>B_SELECT&1){rect(0,176,SCR,64,INK);
    text(6,181,UP_ DN_ " TEMPO    " LF_ RT_ " SWING",WHT);text(6,195,"X  KOPYALA  Y  YAPI" S_ "TIR",WHT);
    text(6,209,"A  GER" I_ " AL  B  TEM" I_ "ZLE",WHT);text(6,223,"START  KAYDET VE " C_ "IK",YEL);}
  if(naming){
    rect(0,60,SCR,112,INK);textc(120,68,"WAV DOSYASININ ADI",WHT);
    for(int i=0;i<14;i++)rect(9+i*16,104,14,2,i==tcol?YEL:DIM);
    for(int i=0;S.title[i]&&i<14;i++){char g[2]={S.title[i],0};text(12+i*16,92,g,i==tcol?YEL:WHT);}
    text(8,120,LF_ RT_ " YER   " UP_ DN_ " HARF   X S" I_ "L",WHT);
    rect(8,138,108,22,RED);textc(62,145,"A  WAV YAZ",WHT);rect(124,138,108,22,DIM);textc(178,145,"B  VAZGE" C_,WHT);
  }
  if(msgMs>0){rect(0,104,SCR,24,RED);textc(120,112,msg,WHT);}
  return fb;
}

/* ---------------------------------------------------------------- baslangic */
void core_init(int sr){
  SR=sr; SEMI[48]=1; for(int i=1;i<=48;i++){SEMI[48+i]=SEMI[47+i]*1.0594630944f;SEMI[48-i]=SEMI[49-i]/1.0594630944f;}
  float d=.012f; for(int i=0;i<17;i++){DEC[i]=d;d*=1.32f;}
  for(int i=0;i<NSY;i++)synth(&SY[i]);
  demo(&demoTmp,0); setState(&demoTmp);
}
