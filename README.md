# Arduino_Tone_Player

An Arduino Uno R3 controls a piano and violin with two ultrasonic distance sensors. Each instrument has 12 notes, spaced 2 cm apart from 5 cm up to 29 cm. The two sides can play together.

## Run the demo on a Mac

1. Download and extract the [portable demo ZIP](Ultrasonic-Instrument-Demo.zip?raw=true).
2. Plug in the flashed Uno over USB. Keep the violin MP3 module, TF card, and speaker connected.
3. Close Arduino IDE’s Serial Monitor if it’s open. Double-click `Start Piano.command` in the extracted folder.

Piano plays through the Mac’s current sound output and repeats the original two-second recording while a note is held. Violin plays through its own MP3 module. The launcher supports Apple silicon and Intel Macs running macOS 11 or later.

## Project files

- [Arduino sketch](UltrasonicInstruments/UltrasonicInstruments.ino)
- [Wiring, note map, and test procedures](Wiring-and-setup.md)
- [Mac player source and launchers](Mac-Instrument)
- [TF-card audio for both instruments](TF-card-audio.zip?raw=true)

The checked-in sketch enables violin on its MP3 module and sends piano notes over USB to the Mac. Set `PIANO_AUDIO` to `true` if using a working piano MP3 module.
