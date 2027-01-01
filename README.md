# 8 Bit Sampler

R36 Plus / R36S gibi ArkOS yüklü el konsollarını **8 bit sampler ve davul makinesine** dönüştürür. Davul, bass, synth ve melodi kanallarıyla 16 adımlı ritim yazar, tuşlarla canlı çalar, kendi WAV seslerinizi 8 bit'e çevirirsiniz.

**Türkçe** · [English](README.en.md) · [Adım adım kullanım](docs/KULLANIM.md) · [Müzikler](muzikler/README.md)

| Liste | Ritim | Pad |
|---|---|---|
| ![Liste sayfası](docs/liste.png) | ![Ritim sayfası](docs/ritim.png) | ![Pad sayfası](docs/pad.png) |
| **Nota** | **Ses** | **Şarkı** |
| ![Nota modu](docs/nota.png) | ![Ses sayfası](docs/ses.png) | ![Şarkı sayfası](docs/sarki.png) |

## Yenilikler (1 Ocak 2027)

- **Şarkı listesi**: şarkılar artık birbirinin üzerine yazılmaz. Yeni oluşturun, kopyalayın, silin, silineni geri getirin.
- **10 hazır ritim** ve A-B-C-D-E bölümlü **Gece Yolu** şarkısı.
- **WAV dosyası şarkının adını taşır**: yazmadan önce adı sorar, aynı adlı eski dosyayı silmez.
- **Kullanıma açık 13 parça**: [müzikler](muzikler/README.md) klasöründe, atıf vererek ücretsiz kullanabilirsiniz.
- **Ekran görüntülü [adım adım anlatım](docs/KULLANIM.md)**, Türkçe ve İngilizce.

Eski sürümden geçişte şarkılarınız listeye taşınır.

## Özellikler

- **8 kanal**: kick, snare, hihat, clap, bass, synth, lead, pluck. 17 hazır 8 bit ses var.
- **Şarkı listesi**: 10 hazır ritim ve beş bölümlü (A-B-C-D-E) bir şarkıyla gelir. 99 şarkıya kadar yeni ekleyin, kopyalayın, adlandırın, silin.
- **16 adım, 8 desen** (A-H), vurgu, adım başına nota, swing ve desen zinciri.
- **Canlı çalma**: yön tuşları ve A/B/X/Y sekiz pad olur. Kayıt en yakın adıma oturur.
- **8 bit ses**: kanal başına 1-8 bit, 2-22 kHz örnekleme hızı, perde, süre, başlangıç/bitiş, ters çalma.
- **Kendi sesleriniz**: WAV dosyaları açılışta 8 bit mono'ya çevrilir.
- **WAV çıktısı**: parçanızı şarkının adıyla ses dosyası olarak SD karta yazar.
- **Otomatik kayıt**: her şarkı kendi dosyasına birkaç saniye içinde kaydedilir.
- ARCADE ana ekranında kendi menüsü olur. Oyunlarınıza ve diğer ayarlara dokunmaz.

## Gereksinimler

- ArkOS yüklü, RK3326 işlemcili bir konsol. 720×720 ekranlı R36 Plus için hazırlandı. Görüntü diğer ekranlarda ortalanır, ama onlarda denenmedi.
- R36 Plus üzerinde (ArkOS, 720×720) denendi: görüntü, ses, tuşlar ve WAV yazma çalışıyor.
- Kurulum için konsolla aynı Wi-Fi'de bir bilgisayar.

Ek yazılım gerekmez; ArkOS'un kendi SDL2 kütüphanesi kullanılır.

## Kurulum

### 1. Konsolda SSH'ı açın
ARCADE → **Options** → **Enable Remote Services**. IP adresi **Options → Network Info** ekranında yazar.

### 2. Dosyaları konsola kopyalayın
Bilgisayarınızda (`KONSOL_IP` yerine konsolun adresini yazın):

```bash
git clone --depth 1 https://github.com/atilcelik/r36-8bit-sampler.git
COPYFILE_DISABLE=1 tar -C r36-8bit-sampler --exclude .git --exclude muzikler -cf - . | ssh ark@KONSOL_IP "mkdir -p ~/sampler-kur && tar -xf - -C ~/sampler-kur"
```

ArkOS'un varsayılan kullanıcı adı ve şifresi `ark` / `ark`. Şifre yazarken ekranda görünmez.

### 3. Kurun

```bash
ssh ark@KONSOL_IP
cd ~/sampler-kur
./install.sh
```

Ekran bir kez yeniden başlar. Sonraki güncellemelerde de aynı adımları uygulayın; şarkılarınız ve sesleriniz silinmez.

### 4. Açın
ARCADE ana ekranında **8 Bit Sampler** sistemine girin, listeden bir ritim seçip START'a basın.

![ARCADE menü görseli](docs/menu-gorseli.png)

## Adım adım kullanım

Şarkı seçmekten WAV almaya kadar 23 adım, ekran görüntüleriyle: **[docs/KULLANIM.md](docs/KULLANIM.md)**

## Tuşlar

L1 / R1 sayfa değiştirir, START çalar ve durdurur.

| Tuş | Liste | Ritim | Pad | Ses | Şarkı |
|---|---|---|---|---|---|
| ▲ ▼ ◀ ▶ | Şarkı seç | Adım ve kanal seç | Hihat, kick, clap, synth çal | Ayar seç, değiştir | Satır seç, değiştir |
| A | Aç; açıksa ritme geç | Adım yaz / sil | Snare çal | Dinle | Onayla, desen ya da harf seç |
| B | | Vurgulu yaz | Lead çal | Ayarı sıfırla | Zincirden sil, önceki harf |
| X | Kopyala | Dinle; basılı + ▲▼ nota | Pluck çal | Dinle | |
| Y | Sil (iki kez bas) | Kanalı sustur | Bass çal | Kanalı sustur | |
| L2 / R2 | 8 satır atla | Önceki / sonraki desen | Canlı kayıt / basılı: seri vuruş | Önceki / sonraki kanal | |

![SELECT menüsü](docs/select.png)

**SELECT basılıyken:** ▲▼ tempo, ◀▶ swing, X deseni kopyala, Y yapıştır, A geri al, B deseni temizle, START kaydet ve çık.

**Listede SELECT basılı + A:** son silinen şarkıyı geri getirir. Hazır ritimlerden silinen olursa listenin sonunda **HAZIR RİTİMLERİ GETİR** satırı çıkar.

**Pad sayfasında SELECT'e kısa basış:** tuşları sırayla bass, synth, lead ve pluck'ın notalarına çevirir.

## Kendi seslerinizi ekleme

WAV dosyalarını `/roms/sampler/samples` klasörüne koyun. SD kartı bilgisayara takabilir ya da SSH kullanabilirsiniz:

```bash
scp *.wav ark@KONSOL_IP:/roms/sampler/samples/
```

Sampler'ı yeniden açın, **SES** sayfasında **KAYNAK** satırından sesi seçin. Ses, o an açık olan şarkıya eklenir. 10 saniyeden uzun sesler kesilir. Alt klasör kullanabilirsiniz. Şarkılar `/roms/sampler/songs` içinde durur.

## Müziği dışarı alma

**ŞARKI** sayfasında **WAV YAP** satırına gelip A'ya basın. Açılan ekranda şarkının adını ◀▶ ve ▲▼ ile yazın (X harf siler), A ile onaylayın. MOD "ŞARKI" ise zincir baştan sona bir kez, "TEK DESEN" ise seçili desen dört kez yazılır. Dosya şarkının adını alır: `/roms/sampler/wav/GECE YOLU.wav`. Aynı ad varsa eskisi silinmez, `GECE YOLU 2.wav` yazılır. Dosya adında Türkçe harfler sadeleşir (Ş → S, Ğ → G), böylece her bilgisayarda açılır. Ses 44,1 kHz, 16 bit mono.

<img src="docs/wav.png" width="360" alt="WAV adı ekranı">

SD kartı bilgisayara takıp `sampler/wav` klasöründen alın ya da Wi-Fi ile kopyalayın:

```bash
scp "ark@KONSOL_IP:/roms/sampler/wav/*.wav" .
```

## Tarayıcıda deneme

Konsolsuz denemek için `web/index.html` dosyasını indirip tarayıcıda açın. Aynı ses motoru çalışır; telefonda dokunmatik tuşlar, bilgisayarda klavye kullanılır.

<img src="docs/tarayici.png" width="300" alt="Tarayıcı sürümü">

## Kaldırma

```bash
~/sampler8/uninstall.sh
```

Menü girişi ve program silinir. `/roms/sampler` içindeki sesleriniz ve şarkılarınız kalır.

## Sorun giderme

- **Log**: `/tmp/sampler8.log`. Ekran, ses ve kumanda bilgisi ile okunamayan WAV'lar burada yazar.
- **ArkOS güncellemesinden sonra menü kayboldu**: `./install.sh` komutunu tekrar çalıştırın.
- **Menüde logo yerine yazı görünüyor**: Logo `R36S-simple-theme` düzenindeki temalar için hazır. Diğer temalarda ad yazıyla görünür, sampler yine açılır.
- **Güvenlik**: SSH'ı açık tutuyorsanız varsayılan şifreyi **Options → Change Password** ile değiştirin.

## Geliştirme

| Dosya | Görevi |
|---|---|
| `src/core.c` | Ses motoru, sıralayıcı ve ekran (donanımdan bağımsız) |
| `src/demos.h` | Hazır ritimler ve şarkı |
| `src/main_sdl.c` | Konsol ön yüzü (SDL2) |
| `src/wasm.c`, `web/page.html` | Tarayıcı sürümü |
| `menu/` | ARCADE menü kaydı ve görselleri |
| `sampler` | Derlenmiş konsol programı (ARM64) |

`./build.sh` konsol programını, `./build_web.sh` tarayıcı sürümünü derler. `./test.sh` testleri çalıştırır, `docs/shots.sh` görselleri üretir. Derleme için `pip install ziglang`, `gcc` ve `libsdl2-dev` gerekir.

Bu proje [Claude Code](https://claude.com/claude-code) ile yapıldı. Yazı tipi: [font8x8](https://github.com/dhepper/font8x8) (kamu malı).

## Müzikler ve atıf

[muzikler/](muzikler/README.md) klasöründeki 13 parçayı videoda, oyunda, yayında ya da ticari işte ücretsiz kullanabilirsiniz. Tek koşul atıf vermektir:

```
Müzik: "Gece Yolu", Atıl Çelik, 8 Bit Sampler
https://github.com/atilcelik/r36-8bit-sampler
CC BY 4.0: https://creativecommons.org/licenses/by/4.0/
```

Sampler ile kendi yaptığınız müzik için atıf gerekmez.

## Lisans

- **Program ve kaynak kod**: [MIT](LICENSE)
- **`muzikler/` klasöründeki parçalar**: [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.tr), Atıl Çelik
