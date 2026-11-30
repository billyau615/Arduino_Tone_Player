import AVFoundation
import Darwin
import Foundation

struct Problem: Error, CustomStringConvertible {
    let description: String
    init(_ description: String) { self.description = description }
}

final class Instruments {
    let samples: [String: AVAudioPlayer]
    let pianoOnly: Bool
    var playing: [String: AVAudioPlayer] = [:]

    init(folder: URL, pianoOnly: Bool) throws {
        self.pianoOnly = pianoOnly
        var loaded: [String: AVAudioPlayer] = [:]
        for number in 1...(pianoOnly ? 12 : 24) {
            let name = String(format: "%04d.mp3", number)
            let clip = try AVAudioPlayer(contentsOf: folder.appendingPathComponent(name))
            clip.pan = pianoOnly ? 0 : (number <= 12 ? -1 : 1)
            clip.volume = 0.65
            clip.numberOfLoops = -1
            loaded[name] = clip
        }
        samples = loaded
    }

    func stop(_ instrument: String) {
        playing.removeValue(forKey: instrument)?.stop()
    }

    func handle(_ line: String) throws {
        let instrument = String(line.prefix(while: { $0 != " " }))
        guard instrument == "Piano" || (instrument == "Violin" && !pianoOnly) else { return }

        if line.contains("(stopped)") || line.contains("(stop requested)") {
            stop(instrument)
        } else if let range = line.range(of: #"mp3/[0-9]{4}\.mp3"#, options: .regularExpression),
                  let clip = samples[String(line[range].dropFirst(4))] {
            stop(instrument)
            clip.currentTime = 0
            guard clip.play() else { throw Problem("Audio playback failed. Check the Mac’s sound output.") }
            playing[instrument] = clip
        } else {
            return
        }
        report(line)
    }
}

func report(_ line: String) {
    print(line)
    fflush(stdout)
}

func openSerial(_ path: String) throws -> Int32 {
    let fd = open(path, O_RDWR | O_NOCTTY | O_NONBLOCK)
    guard fd >= 0 else {
        throw Problem("Cannot open \(path): \(String(cString: strerror(errno))). Close Arduino Serial Monitor and retry.")
    }
    var settings = termios()
    guard tcgetattr(fd, &settings) == 0 else {
        close(fd)
        throw Problem("Could not read the USB serial settings.")
    }
    cfmakeraw(&settings)
    settings.c_cflag |= tcflag_t(CLOCAL | CREAD)
    settings.c_cflag &= ~tcflag_t(CCTS_OFLOW | CRTS_IFLOW)
    guard cfsetspeed(&settings, speed_t(B115200)) == 0, tcsetattr(fd, TCSANOW, &settings) == 0 else {
        close(fd)
        throw Problem("Could not set Arduino serial to 115200 baud.")
    }
    return fd
}

func listen(_ fd: Int32, instruments: Instruments) throws {
    var port = pollfd(fd: fd, events: Int16(POLLIN), revents: 0)
    var buffer = [UInt8](repeating: 0, count: 256)
    var line: [UInt8] = []
    while true {
        let ready = poll(&port, 1, 250)
        if ready < 0 && errno == EINTR { continue }
        if ready < 0 { throw Problem("Serial polling failed.") }
        if ready == 0 { continue }
        if port.revents & Int16(POLLERR | POLLHUP | POLLNVAL) != 0 {
            throw Problem("Arduino disconnected. Reconnect it and run the launcher again.")
        }
        let count = read(fd, &buffer, buffer.count)
        if count < 0 && (errno == EAGAIN || errno == EINTR) { continue }
        guard count > 0 else { throw Problem("Arduino serial closed.") }
        for byte in buffer.prefix(count) {
            if byte == 10 {
                try instruments.handle(String(decoding: line, as: UTF8.self).trimmingCharacters(in: .whitespacesAndNewlines))
                line.removeAll(keepingCapacity: true)
            } else if line.count < 512 {
                line.append(byte)
            }
        }
    }
}

func demo(_ instruments: Instruments) throws {
    try instruments.handle("Piano (playing mp3/0001.mp3) C4")
    Thread.sleep(forTimeInterval: 0.35)
    try instruments.handle("Violin (playing mp3/0017.mp3) G4")
    Thread.sleep(forTimeInterval: 0.5)
    if instruments.pianoOnly {
        guard let piano = instruments.playing["Piano"], piano.isPlaying, instruments.playing["Violin"] == nil else {
            throw Problem("Piano-only routing test failed.")
        }
        var previousTime = piano.currentTime
        var looped = false
        let deadline = ProcessInfo.processInfo.systemUptime + piano.duration * 2
        while piano.isPlaying && ProcessInfo.processInfo.systemUptime < deadline {
            Thread.sleep(forTimeInterval: 0.025)
            let time = piano.currentTime
            if time < previousTime - 0.1 {
                looped = true
                break
            }
            previousTime = time
        }
        guard looped else { throw Problem("Piano did not repeat while the note was held.") }
        try instruments.handle("Piano (stopped)")
        report("Piano-only test passed. The note repeated without a new sensor event.")
        return
    }
    guard instruments.playing["Piano"]?.isPlaying == true, instruments.playing["Violin"]?.isPlaying == true else {
        throw Problem("Both playback tracks did not start.")
    }
    try instruments.handle("Piano (stopped)")
    guard instruments.playing["Piano"] == nil, instruments.playing["Violin"]?.isPlaying == true else {
        throw Problem("Stopping piano affected violin playback.")
    }
    Thread.sleep(forTimeInterval: 0.35)
    try instruments.handle("Violin (stopped)")
    report("Audio test passed. Both instruments overlapped and stopped independently.")
}

do {
    let arguments = CommandLine.arguments
    let options = arguments.dropFirst()
    let pianoOnly = options.contains("--piano-only")
    let folder = URL(fileURLWithPath: arguments[0]).standardizedFileURL.deletingLastPathComponent()
        .appendingPathComponent("Samples")
    let instruments = try Instruments(folder: folder, pianoOnly: pianoOnly)
    if options.contains("--demo") {
        try demo(instruments)
    } else {
        let ports = try FileManager.default.contentsOfDirectory(atPath: "/dev").filter {
            $0.hasPrefix("cu.usbmodem") || $0.hasPrefix("cu.usbserial")
        }.sorted()
        let path: String
        if let selected = options.first(where: { $0.hasPrefix("/dev/") }) {
            path = selected
        } else if ports.count == 1, let onlyPort = ports.first {
            path = "/dev/\(onlyPort)"
        } else {
            throw Problem(ports.isEmpty ? "No Arduino USB port found. Connect the Uno with a USB data cable." : "Multiple USB serial ports found. Pass the Uno’s /dev/cu.* path to the launcher.")
        }
        let fd = try openSerial(path)
        defer { close(fd) }
        let routing = pianoOnly ? "Piano on Mac, violin on MP3 module." : "Piano left, violin right."
        report("Listening on \(path) at 115200 baud. \(routing) Control-C to stop.")
        try listen(fd, instruments: instruments)
    }
} catch {
    fputs("\(error)\n", stderr)
    exit(EXIT_FAILURE)
}
