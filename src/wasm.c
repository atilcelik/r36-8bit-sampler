/* Tarayici on yuzu icin disa acilan islevler */
#include "core.h"
#define X(n) __attribute__((export_name(#n)))
static u8 in[24*1024*1024]; static char nm[256]; static i16 pcm[8192];
X(inbuf) u8*w_in(void){return in;}  X(insize) int w_ins(void){return sizeof in;}
X(namebuf) char*w_nm(void){return nm;}
X(init) void w_init(int sr){core_init(sr);}
X(render) i16*w_r(int n){core_render(pcm,n>8192?8192:n);return pcm;}
X(button) void w_b(int b,int d){core_button(b,d);}
X(tick) void w_t(int ms){core_tick(ms);}
X(draw) u32*w_d(void){return core_draw();}
X(addwav) int w_a(int len){return core_add_wav(nm,in,len);}
X(poll) int w_p(void){return core_poll();}
X(state) u8*w_s(void){return core_state();}  X(statesize) int w_ss(void){return core_state_size();}
X(songadd) int w_sa(int i,int len){return core_song_add(i,in,len);}  X(boot) void w_bo(int last,int len){core_boot(last,len?in:0,len);}
X(song) const u8*w_so(int i){return core_song(i);}  X(commit) void w_c(void){core_commit();}
X(result) void w_re(int r,int i,int ok){core_result(r,i,ok);}
