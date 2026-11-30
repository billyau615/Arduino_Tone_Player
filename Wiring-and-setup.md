# Ultrasonic piano and violin

The Uno reads one distance sensor per instrument. Start with the two sensors and the Serial Monitor. For sound, add a separate MP3-TF-16P, TF card, and speaker for each instrument. The players can sound together, while the Uno staggers the ultrasonic pings to reduce interference.

## 1. Wire the sensors and test with USB

This wiring assumes each RCWL-9610A is an HC-SR04-style breakout with `VCC`, `TRIG`, `ECHO`, and `GND` pins in GPIO mode. Use the labels printed on each board to identify the pins. [Sensor module datasheet](https://littlebirdelectronics.com.au/rails/active_storage/blobs/proxy/BAh7BkkiC19yYWlscwY6BkVUewdJIglkYXRhBjsAVGkCe%2FRJIghwdXIGOwBUSSIMYmxvYl9pZAY7AEY%3D--8e49c06ba7ad576375bddcdfea8358135059e860/Ultrasonic_Ranging_Module_HC-SR04-R__SEN-28798.pdf)

| Sensor pin | Piano connection | Violin connection |
| --- | --- | --- |
| `VCC` | Uno `5V` | Uno `5V` |
| `GND` | Uno `GND` | Uno `GND` |
| `TRIG` | Uno `D2` | Uno `D4` |
| `ECHO` | Uno `D3` | Uno `D5` |

Mount the sensors side by side with room to move one hand in front of each. Aim them so neither points toward the other. Measure from the front of the transducers. Keep nearby surfaces clear of the sensing area. A flat piece of cardboard is useful for checking distances before trying your hands.

1. Open `UltrasonicInstruments/UltrasonicInstruments.ino` in Arduino IDE. Set `PIANO_AUDIO` and `VIOLIN_AUDIO` to `false` for this sensor-only test.
2. Connect the Uno by USB. Select **Arduino Uno** and the Uno’s port, then upload. Open **Serial Monitor** at **115200 baud**. The MP3 modules, cards, and speakers can stay disconnected.
3. Hold one target at about 6 cm on the piano side and another at about 10 cm on the violin side. Then remove the piano target while the violin target is still in place. You should see output like this, with distances based on your own readings.

```text
Piano (playing mp3/0001.mp3) C4 at 6.0 cm
Violin (playing mp3/0015.mp3) E4 at 10.0 cm
Piano (stopped)
```

A held note logs once. The Uno alternates pings 40 ms apart, so each side gets a new reading about every 80 ms. After a note starts, the hand moves about 3 mm past the band boundary before changing pitch. Piano requires two consecutive readings in the new band, while violin responds on the first qualifying reading. Two consecutive missing or out-of-range readings stop that side. The Uno continues reading both sensors while either player starts a track.

## 2. Prepare the TF cards

Use FAT32 cards of up to 32 GB. Unzip `TF-card-audio.zip` and copy the `mp3` folder inside **Piano card** to the root of the piano card. Copy the `mp3` folder inside **Violin card** to the root of the violin card. The card root should contain `mp3` directly. Use the exact supplied numeric filenames. If copying from macOS creates hidden files such as `._0001.mp3`, run `dot_clean` on the mounted card before ejecting it. [DFRobot card specifications](https://wiki.dfrobot.com/dfr0299) · [Card file naming instructions](https://wiki.dfrobot.com/dfr0299/docs/20905)

| Distance in cm, upper bound excluded | Pitch | Piano `mp3/` | Violin `mp3/` |
| --- | --- | --- | --- |
| 5.0–7.0 | C4 | `0001.mp3` | `0013.mp3` |
| 7.0–9.0 | D4 | `0002.mp3` | `0014.mp3` |
| 9.0–11.0 | E4 | `0003.mp3` | `0015.mp3` |
| 11.0–13.0 | F4 | `0004.mp3` | `0016.mp3` |
| 13.0–15.0 | G4 | `0005.mp3` | `0017.mp3` |
| 15.0–17.0 | A4 | `0006.mp3` | `0018.mp3` |
| 17.0–19.0 | B4 | `0007.mp3` | `0019.mp3` |
| 19.0–21.0 | C5 | `0008.mp3` | `0020.mp3` |
| 21.0–23.0 | D5 | `0009.mp3` | `0021.mp3` |
| 23.0–25.0 | E5 | `0010.mp3` | `0022.mp3` |
| 25.0–27.0 | F5 | `0011.mp3` | `0023.mp3` |
| 27.0–29.0 | G5 | `0012.mp3` | `0024.mp3` |

A missing echo, a reading below 5.0 cm, or a reading of 29.0 cm or more selects silence. The sketch uses the pitches in your supplied samples. To move the playing range, change `FIRST_NOTE_MM` near the top of the sketch.

## 3. Wire the MP3 players and speakers

The connections below assume MP3-TF-16P or DFPlayer Mini-compatible boards with the 9600 baud serial interface and an active-low `BUSY` pin. Keep the Uno on USB and power both MP3 boards from a separate regulated 5 V supply rated for 2 A. Join the supply ground to Uno `GND` and both player grounds. The supply’s `+5V` feeds the two MP3 modules only. [MP3-TF-16P manufacturer pinout and protocol](https://www.yxin18.com/kp/2015102348.html)

| MP3 player pin | Piano player connection | Violin player connection |
| --- | --- | --- |
| `VCC` | External supply `+5V` | External supply `+5V` |
| `GND` | Common ground | Common ground |
| `RX` | Uno `D10` through a divider | Uno `D11` through a separate divider |
| `BUSY` | Uno `D6` | Uno `D7` |
| `SPK1` and `SPK2` | Across the piano speaker | Across the violin speaker |

Use a separate 1 kΩ and 2 kΩ divider for each player’s `RX`. The divider takes the Uno’s 5 V serial signal to about 3.3 V. Two 1 kΩ resistors in series make each 2 kΩ leg, so six 1 kΩ resistors cover both players.

```text
Uno D10 or D11 --- 1 kΩ ---+--- MP3 RX
                          |
                         2 kΩ
                          |
                      Common GND
```

Use the two `SPK` pins as a pair for each passive speaker. Keep both speaker terminals isolated from ground and from the other player’s speaker terminals. For direct drive, an 8 Ω passive speaker rated for about 2 W is a starting point if your exact module supports that load. Leave player `TX`, Uno `A0` and `A1`, and unused MP3 pins unwired. [DFRobot speaker and UART documentation](https://wiki.dfrobot.com/dfr0299)

1. Insert both cards with the power off, then power the Uno and players.
2. Set `PIANO_AUDIO` and `VIOLIN_AUDIO` to `true` and upload. Enable just one flag to bring up a single player first. The sketch starts at volume `30` out of `30`.
3. Trigger each side and then both together. Moving or removing one hand should affect only the corresponding speaker. Serial Monitor says `requested` for a side in audio mode to report the selected file.

In audio mode, holding a note repeats its MP3. The supplied piano clip’s attack and decay repeat as part of the recording. Changing pitch switches to another of the 12 recorded notes. If you see a `player did not signal playback` message, check that player’s `RX` divider, common ground, `BUSY` wire, card format, and filenames.

## 4. Test both players before connecting speakers

Leave `SPK1` and `SPK2` open on both modules. Power down before wiring. Wire `RX`, `BUSY`, `VCC`, and `GND` as above and insert the prepared cards. With the speaker pins open, you can use the USB-powered Uno’s `5V` rail for a bench test if you have no separate supply. If using the external 5 V supply, connect only the grounds between the Uno and that supply.

Set both audio flags to `true`, upload, and open Serial Monitor at **115200 baud**. Start with both sensor areas clear. Hold a target roughly 6 cm from the piano sensor, add a second target roughly 10 cm from the violin sensor, then remove the piano target followed by the violin target. Watch for these `BUSY` readings among the file requests.

```text
BUSY | Piano idle | Violin idle
BUSY | Piano playing | Violin idle
BUSY | Piano playing | Violin playing
BUSY | Piano idle | Violin playing
BUSY | Piano idle | Violin idle
```

The `requested` lines show which files the Uno selected. The `BUSY` lines come from the actual modules and show whether playback started, overlapped, and stopped. A listening test checks the pitch and audio quality once you add speakers. [MP3-TF-16P manufacturer pinout](https://www.yxin18.com/kp/2015102348.html)

## 5. Piano fallback on the Mac

The fallback sketch uses `PIANO_AUDIO = false` and `VIOLIN_AUDIO = true`. Leave both sensors and the working violin player wired. Close Serial Monitor and open `Mac-Instrument/Play-Piano-On-Mac.command`. Piano plays through the Mac and violin plays through its MP3 module. For a matching replacement piano module, set `PIANO_AUDIO` back to `true`, close the Mac player, and upload again.
