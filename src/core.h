/* 8 BIT SAMPLER cekirdegi: donanimdan bagimsiz ses motoru, sirali calici ve ekran. */
#ifndef CORE_H
#define CORE_H
typedef unsigned char u8; typedef signed char i8; typedef short i16;
typedef unsigned int u32; typedef unsigned long long u64;
#define SCR 240
/* Tus numaralari hapanel.py ile ayni (ArkOS, R36S Plus). */
enum { B_B, B_A, B_X, B_Y, B_L1, B_R1, B_L2, B_R2, B_UP, B_DOWN, B_LEFT, B_RIGHT, B_SELECT, B_START, B_COUNT };
/* core_poll sonucu: kod<<8 | yer */
enum { REQ_NONE, REQ_SAVE, REQ_LOAD, REQ_AUTOSAVE, REQ_QUIT, REQ_EXPORT };
void core_init(int sample_rate);
void core_render(i16 *out, int n);          /* mono */
void core_button(int b, int down);
void core_tick(int ms);
u32 *core_draw(void);                       /* SCR x SCR, 0xAARRGGBB */
int  core_add_wav(const char *name, const u8 *d, int len);  /* 1: tamam */
int  core_poll(void);
u8  *core_state(void);
int  core_state_size(void);
int  core_load_state(const u8 *d, int len); /* 1: tamam */
void core_result(int req, int ok);          /* kaydet/yukle sonucu */
/* WAV: basla, 0 donene kadar parca parca cek. Sarki modunda zincir bir kez, yoksa desen 4 kez calinir. */
void core_export_start(void);
int  core_export(i16 *out, int n);
void core_slots(int mask);                  /* dolu kayit yerleri */
#endif
