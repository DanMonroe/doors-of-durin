# R4.8 • Mega audio bench

This project targets the **Mega 2560** with the existing [Adafruit Music Maker 1788](https://www.adafruit.com/product/1788). Keep the R4 and motor supply disconnected for the audio bench. Audio has no authority over door motion.

## Before fitting the shield

1. With power removed, inspect the actual PCB revision. Read the [Adafruit SPI instructions](https://learn.adafruit.com/adafruit-music-maker-shield-vs1053-mp3-wav-wave-ogg-vorbis-player/pinouts). The older Mega setup requires the 2×3 socket and SPI jumpers. Adafruit changed routing in August 2023. Verify the board before modifying jumpers.
2. The firmware expects hardware SPI through the ICSP header, D7 codec select, D6 data select, D4 SD select and D3 DREQ. It polls DREQ. D53 stays an output for Mega SPI operation.
3. Connect the shield's **3.5 mm stereo line out** to a confirmed analog AUX input on the Vizio. Leave the amplifier speaker terminals unused. Select AUX and start at low soundbar volume. See the [audio output guide](https://learn.adafruit.com/adafruit-music-maker-shield-vs1053-mp3-wav-wave-ogg-vorbis-player/pinouts).
4. Copy GRIND.MP3 and SETTLE.MP3 to the root of a compatible FAT-formatted microSD. Avoid overwriting originals. Insert the card before power-up. Use short untagged MP3s. Swap files with power off. Optional preview names are SPEAK.MP3, MAGIC.MP3 and RUMBLE.MP3.
5. To rebuild the two example MP3s from existing simulator audio, run `python3 prepare_card.py` with FFmpeg installed. Extract the resulting zip before copying. This conversion does not supply voice or additional effects.

## USB preview

Open this directory in PlatformIO with the full repository layout. Build with `pio run -e mega_audio`. Verify the Mega port before uploading that environment to the detached Mega. Open Serial Monitor at 115200, send one lower-case character per command and wait for Audio ready. No automatic playback at boot.

| Key | Action |
|---|---|
| g | Five-second grinding preview |
| d | Simulate confirmed arrival during grinding and play SETTLE once |
| s | Test settling by itself |
| x | Stop playback |
| m / u | Mute / unmute without resuming |
| + / - | Change level by five percentage points from 25% at boot |
| v / a / r | Preview optional speech / magic / rumble |

On an SD or decoder error, inspect the hardware and reset the Mega. Missing files are skipped. Confirm playback quality, stop latency, volume and loop gaps by ear. The codec reset adds a pause between tracks. Playback service reads at most 32 bytes per loop. SD calls and decoder reset can still block. The audio timeout is not a motor interlock.

## Receive-only integration build

`pio run -e mega_listener` enables 115200 baud Serial1 RX for decoded UART bytes carrying the [R4.5 binary protocol](../Durin_R4/README.md). This is a bench target. No physical link is selected or connected. An RS485 pair requires a suitable receiver. The current R4 dry firmware does not broadcast these frames. Do not connect RS485 directly to Mega pins.

The listener requires a nonmoving baseline after startup or a 500 ms link timeout. It starts grinding on a fresh opening, closing or jog transition. It stops on STOP, fault, delay, idle, unknown or lost updates. Reconnection mid-move stays quiet. A 30 s playback cap bounds long clips. USB mute, stop and level remain available. Idle does not prove arrival, so automatic settling awaits an explicit confirmed-completion message. No microphone, voice activation or motion requests are enabled.

Run `sh tests/check.sh` with C++17 to exercise the audio policy and the R4 simulator through encoded status frames. Physical shield, SD, soundbar and wiring validation remain pending.
