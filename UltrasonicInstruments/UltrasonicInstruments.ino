#include <Arduino.h>
#include <SoftwareSerial.h>

// Set a flag to false to test that side with Serial Monitor only.
const bool PIANO_AUDIO = false; // The Mac plays piano from its serial messages.
const bool VIOLIN_AUDIO = true;

const int FIRST_NOTE_MM = 50;
const int NOTE_WIDTH_MM = 20;
const int NOTE_COUNT = 12;
const int NOTE_BUFFER_MM = 3;
const unsigned long PING_GAP_MS = 40;
const unsigned long COMMAND_GAP_MS = 65;
const unsigned long LOOP_AFTER_MS = 160;
const unsigned long START_TIMEOUT_MS = 600;
const char* notes[NOTE_COUNT] = {
  "C4", "D4", "E4", "F4", "G4", "A4", "B4", "C5", "D5", "E5", "F5", "G5"
};

// A0 and A1 are unused RX pins. Only the TX pins (10 and 11) are wired.
SoftwareSerial pianoPort(A0, 10);
SoftwareSerial violinPort(A1, 11);

struct Instrument {
  const char* name;
  int trig;
  int echo;
  int busy;
  int firstFile;
  bool audio;
  int currentNote;
  int pendingNote;
  int sentNote;
  byte missedReadings;
  bool loopPending;
  unsigned long lastCommandMs;
};

// A note index of -1 means silence. Index 0 is the lowest note.
Instrument piano = {"Piano", 2, 3, 6, 1, PIANO_AUDIO, -1, -1, -1, 0, false, 0};
Instrument violin = {"Violin", 4, 5, 7, 13, VIOLIN_AUDIO, -1, -1, -1, 0, false, 0};

void playerCommand(SoftwareSerial& port, byte command, byte value) {
  // MP3-TF-16P serial command. All values used here fit in one byte.
  uint16_t checksum = -(0xFF + 0x06 + command + value);
  byte packet[] = {0x7E, 0xFF, 0x06, command, 0x00, 0x00, value,
                   highByte(checksum), lowByte(checksum), 0xEF};
  for (int i = 0; i < 10; i++) {
    port.write(packet[i]);
  }
}

void startPlayer(Instrument& side, SoftwareSerial& port) {
  port.begin(9600);
  port.stopListening();
  playerCommand(port, 0x09, 2);  // Select the TF card.
  delay(250);
  playerCommand(port, 0x06, 30); // Set startup volume to 30 out of 30.
  delay(100);
  playerCommand(port, 0x16, 0);  // Stop any playback on startup.
  side.lastCommandMs = millis();
}

int readDistance(Instrument& side) {
  digitalWrite(side.trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(side.trig, LOW);
  unsigned long echoTime = pulseIn(side.echo, HIGH, 5000);
  // pulseIn returns 0 on timeout. A zero distance also maps to silence.
  return (echoTime * 10 + 29) / 58;
}

void checkInstrument(Instrument& side, bool confirmChange) {
  int distance = readDistance(side);
  int nextNote = -1;
  if (distance >= FIRST_NOTE_MM && distance < FIRST_NOTE_MM + NOTE_COUNT * NOTE_WIDTH_MM) {
    side.missedReadings = 0;
    if (side.currentNote >= 0) {
      int lower = FIRST_NOTE_MM + side.currentNote * NOTE_WIDTH_MM;
      int upper = lower + NOTE_WIDTH_MM;
      // Keep the current note if the hand only wobbles near the boundary.
      if (distance >= lower - NOTE_BUFFER_MM && distance < upper + NOTE_BUFFER_MM) {
        side.pendingNote = -1;
        return;
      }
    }
    nextNote = (distance - FIRST_NOTE_MM) / NOTE_WIDTH_MM;
  } else {
    side.pendingNote = -1;
    if (side.currentNote >= 0 && ++side.missedReadings < 2) {
      return;  // Ignore one missing or out-of-range echo.
    }
  }

  if (nextNote == side.currentNote) {
    return;
  }
  if (confirmChange && nextNote >= 0 && nextNote != side.pendingNote) {
    side.pendingNote = nextNote;
    return;  // Piano needs two consecutive readings in the new band.
  }
  side.pendingNote = -1;
  side.currentNote = nextNote;

  Serial.print(side.name);
  if (nextNote == -1) {
    Serial.println(side.audio ? " (stop requested)" : " (stopped)");
    return;
  }

  int fileNumber = side.firstFile + nextNote;
  char filename[16];
  snprintf(filename, sizeof(filename), "%04d.mp3", fileNumber);
  Serial.print(side.audio ? " (requested mp3/" : " (playing mp3/");
  Serial.print(filename);
  Serial.print(") ");
  Serial.print(notes[nextNote]);
  Serial.print(" at ");
  Serial.print(distance / 10.0, 1);
  Serial.println(" cm");
}

void updatePlayer(Instrument& side, SoftwareSerial& port) {
  if (!side.audio) {
    return;
  }
  unsigned long elapsed = millis() - side.lastCommandMs;
  if (elapsed < COMMAND_GAP_MS) {
    return;
  }

  if (side.currentNote != side.sentNote) {
    side.sentNote = side.currentNote;
    side.loopPending = side.sentNote >= 0;
    if (side.loopPending) {
      playerCommand(port, 0x12, side.firstFile + side.sentNote);
    } else {
      playerCommand(port, 0x16, 0);
    }
    side.lastCommandMs = millis();
  } else if (side.loopPending && elapsed >= LOOP_AFTER_MS) {
    // Only enable looping once the note has been held and the module is playing.
    // This leaves the serial link free for quick changes while the hand moves.
    if (digitalRead(side.busy) == LOW) {
      playerCommand(port, 0x19, 0);
      side.loopPending = false;
      side.lastCommandMs = millis();
    } else if (elapsed >= START_TIMEOUT_MS) {
      side.loopPending = false;
      Serial.print(side.name);
      Serial.println(" player did not signal playback. Check BUSY, RX and TF card.");
    }
  }
}

void showPlayerStatus() {
  // BUSY is LOW during playback and HIGH when idle.
  static int lastPianoStatus = -1;
  static int lastViolinStatus = -1;
  int pianoStatus = piano.audio ? digitalRead(piano.busy) : -1;
  int violinStatus = violin.audio ? digitalRead(violin.busy) : -1;
  if (pianoStatus == lastPianoStatus && violinStatus == lastViolinStatus) {
    return;
  }
  lastPianoStatus = pianoStatus;
  lastViolinStatus = violinStatus;

  Serial.print("BUSY | Piano ");
  Serial.print(!piano.audio ? "off" : (pianoStatus == LOW ? "playing" : "idle"));
  Serial.print(" | Violin ");
  Serial.println(!violin.audio ? "off" : (violinStatus == LOW ? "playing" : "idle"));
}

void setup() {
  Serial.begin(115200);
  pinMode(piano.trig, OUTPUT);
  pinMode(piano.echo, INPUT);
  pinMode(violin.trig, OUTPUT);
  pinMode(violin.echo, INPUT);
  if (PIANO_AUDIO || VIOLIN_AUDIO) {
    delay(2000);  // Wait for the players to read their TF cards.
  }
  if (PIANO_AUDIO) {
    pinMode(piano.busy, INPUT);
    startPlayer(piano, pianoPort);
  }
  if (VIOLIN_AUDIO) {
    pinMode(violin.busy, INPUT);
    startPlayer(violin, violinPort);
  }
  Serial.println("Ultrasonic instruments ready.");
}

void loop() {
  static unsigned long lastPingMs = 0;
  static bool readPiano = true;

  unsigned long now = millis();
  if (now - lastPingMs >= PING_GAP_MS) {
    lastPingMs = now;
    // Alternate pings so the sensors do not pick up each other's echoes.
    if (readPiano) {
      checkInstrument(piano, true);
    } else {
      checkInstrument(violin, false);
    }
    readPiano = !readPiano;
  }

  updatePlayer(piano, pianoPort);
  updatePlayer(violin, violinPort);
  showPlayerStatus();
}
