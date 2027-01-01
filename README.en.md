# 8 Bit Sampler

Turns ArkOS handhelds such as the R36 Plus / R36S into an **8-bit sampler and drum machine**. Write 16-step beats with drum, bass, synth and melody tracks, play live with the buttons, and turn your own WAV files into 8-bit sounds.

[Türkçe](README.md) · **English** · [Step-by-step guide](docs/GUIDE.en.md) · [Music](muzikler/README.md#english)

| List | Beat | Pads |
|---|---|---|
| ![List page](docs/liste.png) | ![Beat page](docs/ritim.png) | ![Pad page](docs/pad.png) |
| **Notes** | **Sound** | **Song** |
| ![Note mode](docs/nota.png) | ![Sound page](docs/ses.png) | ![Song page](docs/sarki.png) |

The interface is in Turkish. The [guide](docs/GUIDE.en.md) translates every screen.

## What's new (1 January 2027)

- **Song list**: songs no longer overwrite each other. Create, copy, delete and restore them.
- **10 starter beats** and **Gece Yolu** ("Night Road"), a full song with A-B-C-D-E sections.
- **WAV files carry the song's name**: the sampler asks for the name first and never replaces an older file.
- **13 tracks you can use**: free with credit, in the [music folder](muzikler/README.md#english).
- **[Step-by-step guide](docs/GUIDE.en.md) with screenshots**, in Turkish and English.

When you update from an older version, your songs move into the list.

## Features

- **8 tracks**: kick, snare, hihat, clap, bass, synth, lead, pluck, with 17 built-in 8-bit sounds.
- **Song list**: up to 99 songs, each saved automatically to its own file within a few seconds.
- **16 steps, 8 patterns** (A-H), accents, per-step notes, swing and pattern chaining.
- **Live playing**: the D-pad and A/B/X/Y become eight pads. Recording snaps to the nearest step.
- **8-bit sound**: 1-8 bits and 2-22 kHz per track, pitch, decay, start/end and reverse.
- **Your own sounds**: WAV files are converted to 8-bit mono at startup.
- **WAV export** to the SD card.
- Its own entry on the ARCADE (EmulationStation) main screen. Games and other settings are left alone.

## Requirements

- A handheld with an RK3326 chip running ArkOS. Made for and tested on an R36 Plus with a 720×720 screen. On other screens the picture is centred, but that is untested.
- A computer on the same Wi-Fi for installing.

No extra software is needed; it uses ArkOS's own SDL2 library.

## Installing

### 1. Turn on SSH on the console
ARCADE → **Options** → **Enable Remote Services**. The IP address is under **Options → Network Info**.

### 2. Copy the files to the console
On your computer (replace `KONSOL_IP` with the console's address):

```bash
git clone --depth 1 https://github.com/atilcelik/r36-8bit-sampler.git
COPYFILE_DISABLE=1 tar -C r36-8bit-sampler --exclude .git --exclude muzikler -cf - . | ssh ark@KONSOL_IP "mkdir -p ~/sampler-kur && tar -xf - -C ~/sampler-kur"
```

The default ArkOS user name and password are `ark` / `ark`. Nothing shows while you type the password.

### 3. Install

```bash
ssh ark@KONSOL_IP
cd ~/sampler-kur
./install.sh
```

The screen restarts once. Use the same steps for later updates; your songs and sounds are kept.

### 4. Open it
Go to **8 Bit Sampler** on the ARCADE main screen, pick a beat and press START.

## Controls

L1 / R1 change page, START plays and stops.

| Button | List | Beat | Pads | Sound | Song |
|---|---|---|---|---|---|
| ▲ ▼ ◀ ▶ | Pick a song | Pick step and track | Play hihat, kick, clap, synth | Pick and change a setting | Pick and change a row |
| A | Open; if open, go to the beat | Add / remove step | Play snare | Listen | Confirm, next pattern or letter |
| B | | Accented step | Play lead | Reset setting | Clear from chain, previous letter |
| X | Copy | Listen; hold + ▲▼ for the note | Play pluck | Listen | |
| Y | Delete (press twice) | Mute track | Play bass | Mute track | |
| L2 / R2 | Jump 8 rows | Previous / next pattern | Record / hold to repeat hits | Previous / next track | |

**Holding SELECT:** ▲▼ tempo, ◀▶ swing, X copy pattern, Y paste, A undo, B clear pattern, START save and exit. On the list, **SELECT + A** restores the last deleted song.

**Tapping SELECT on the pad page** switches the buttons to bass, synth, lead and pluck notes in turn.

## Your own sounds

```bash
scp *.wav ark@KONSOL_IP:/roms/sampler/samples/
```

You can also copy them to `sampler/samples` on the SD card. Reopen the sampler and pick the sound on the **KAYNAK** row of the **SES** page. Sounds longer than 10 seconds are cut.

## Getting your music out

Press A on **WAV YAP** on the **ŞARKI** page and write the name. In song mode the whole chain is written once; in single pattern mode (TEK DESEN) the pattern is written four times. Files are 44.1 kHz, 16-bit mono in `/roms/sampler/wav`. Turkish letters are simplified in file names.

```bash
scp "ark@KONSOL_IP:/roms/sampler/wav/*.wav" .
```

## Try it in a browser

Download `web/index.html` and open it. It runs the same sound engine with touch buttons or a keyboard. WAV export works on the console only.

## Uninstalling

```bash
~/sampler8/uninstall.sh
```

Your sounds and songs in `/roms/sampler` stay. The log is `/tmp/sampler8.log`.

## Music and credit

You may use the 13 tracks in [muzikler/](muzikler/README.md#english) for free in videos, games, streams or commercial work. The only condition is credit:

```
Music: "Gece Yolu", Atıl Çelik, 8 Bit Sampler
https://github.com/atilcelik/r36-8bit-sampler
CC BY 4.0: https://creativecommons.org/licenses/by/4.0/
```

Music you make yourself with the sampler needs no credit.

## License

- **Program and source code**: [MIT](LICENSE)
- **Tracks in `muzikler/`**: [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), Atıl Çelik

Made with [Claude Code](https://claude.com/claude-code). Font: [font8x8](https://github.com/dhepper/font8x8) (public domain).
