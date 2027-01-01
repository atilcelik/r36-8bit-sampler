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
X(load) int w_l(int len){return core_load_state(in,len);}
X(result) void w_re(int r,int ok){core_result(r,ok);}  X(slots) void w_sl(int m){core_slots(m);}
