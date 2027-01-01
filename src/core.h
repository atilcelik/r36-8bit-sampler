/* 8 BIT SAMPLER cekirdegi: donanimdan bagimsiz ses motoru, sirali calici ve ekran. */
#ifndef CORE_H
#define CORE_H
typedef unsigned char u8; typedef signed char i8; typedef short i16;
typedef unsigned int u32; typedef unsigned long long u64;
#define SCR 240
/* Tus numaralari hapanel.py ile ayni (ArkOS, R36S Plus). */
enum { B_B, B_A, B_X, B_Y, B_L1, B_R1, B_L2, B_R2, B_UP, B_DOWN, B_LEFT, B_RIGHT, B_SELECT, B_START, B_COUNT };
/* core_poll sonucu: kod<<8 | yer */
/* WRITE: core_song(yer) yaz; REMOVE: yeri sil; LAST: acik sarki numarasini yaz */
enum { REQ_NONE, REQ_WRITE, REQ_REMOVE, REQ_LAST, REQ_QUIT, REQ_EXPORT };
#define SONGS 99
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
void core_result(int req, int slot, int ok);
/* Acilis: her dosya icin core_song_add, sonra bir kez core_boot. last 0 ise ilk acilis:
   hazir ritimler eklenir, varsa eski surumun calisma kaydi (old) listeye alinir. */
int  core_song_add(int slot, const u8 *d, int len);
void core_boot(int last, const u8 *old, int len);
const u8 *core_song(int slot);
int  core_page(void);
void core_commit(void);                     /* bekleyen degisikligi yazilacaklara koy */
/* WAV: basla, 0 donene kadar parca parca cek. Sarki modunda zincir bir kez, yoksa desen 4 kez calinir. */
void core_wav_name(char out[32]);           /* sarki adi, dosya adina uygun (ASCII), uzantisiz */
void core_export_start(void);
int  core_export(i16 *out, int n);
#endif
