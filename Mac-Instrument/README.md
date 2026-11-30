# Play the ultrasonic instruments through the Mac

1. Connect the Uno and both sensors over USB. The Uno should run the 2 cm sketch with both audio flags set to `false`.
2. Close Arduino IDE’s Serial Monitor so the player can read the USB port.
3. Open `Play-On-Mac.command`. Hold a hand in the 5–29 cm playing range of each sensor. Piano plays on the left and violin on the right through the Mac’s current sound output.
4. Press Control-C in the player window to stop. Reopen Arduino Serial Monitor when needed.

Run `./Play-On-Mac.command --demo` from Terminal to play the short built-in stereo test without the Uno. Keep the launcher, executable, and `Samples` folder together. The executable supports Apple silicon and Intel Macs running macOS 11 or later. The Swift source is included alongside it.

## Piano on Mac and violin on its module

Set `PIANO_AUDIO` to `false` and `VIOLIN_AUDIO` to `true` in the Uno sketch. Use `Play-Piano-On-Mac.command` after closing Arduino IDE’s Serial Monitor. Piano plays the original two-second recordings through the Mac and loops until the hand moves to another note or leaves the range. Violin still plays through its own MP3 module and speaker.
