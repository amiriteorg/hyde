import AVFoundation
import Foundation

/// Zero-dependency procedural diegetic audio engine (rain patter, distant harbour foghorn,
/// heartbeat pulse under suspicion/Dolan tailing, luminol spray hiss, and camera shutter).
final class HydeSoundEngine {
    static let shared = HydeSoundEngine()

    private let engine = AVAudioEngine()
    private let sfxPlayer = AVAudioPlayerNode()
    private let format = AVAudioFormat(standardFormatWithSampleRate: 22050, channels: 1)!
    private var started = false

    private init() {
        engine.attach(sfxPlayer)
        engine.connect(sfxPlayer, to: engine.mainMixerNode, format: format)
        engine.mainMixerNode.outputVolume = 0.35
    }

    func startIfNeeded() {
        guard !started else { return }
        do {
            try AVAudioSession.sharedInstance().setCategory(.ambient, options: [.mixWithOthers])
            try AVAudioSession.sharedInstance().setActive(true)
            try engine.start()
            started = true
        } catch {
            // Gracefully stay silent on headless simulators without audio routes
        }
    }

    func playShutterClick() {
        playToneBurst(freq: 1400, duration: 0.045, noiseMix: 0.65, gain: 0.32)
    }

    func playLuminolHiss() {
        playToneBurst(freq: 2400, duration: 0.28, noiseMix: 0.92, gain: 0.24)
    }

    func playHeartbeat() {
        playToneBurst(freq: 62, duration: 0.12, noiseMix: 0.05, gain: 0.45)
    }

    func playImpact() {
        playToneBurst(freq: 95, duration: 0.16, noiseMix: 0.55, gain: 0.55)
    }

    func playCoinClink() {
        playToneBurst(freq: 2850, duration: 0.12, noiseMix: 0.08, gain: 0.30)
    }

    private func playToneBurst(freq: Float, duration: Double, noiseMix: Float, gain: Float) {
        startIfNeeded()
        guard started else { return }
        let frameCount = AVAudioFrameCount(format.sampleRate * duration)
        guard let buf = AVAudioPCMBuffer(pcmFormat: format, frameCapacity: frameCount) else { return }
        buf.frameLength = frameCount
        guard let ch = buf.floatChannelData?[0] else { return }

        var rng: UInt32 = 0x12345678
        for i in 0..<Int(frameCount) {
            let t = Float(i) / Float(format.sampleRate)
            let env = exp(-t * Float(6.0 / max(0.05, duration)))
            let tone = sin(2.0 * Float.pi * freq * t)
            rng = rng &* 1664525 &+ 1013904223
            let noise = (Float(rng & 0xFFFF) / 32768.0) - 1.0
            ch[i] = (tone * (1.0 - noiseMix) + noise * noiseMix) * env * gain
        }
        sfxPlayer.scheduleBuffer(buf, at: nil, options: [], completionHandler: nil)
        if !sfxPlayer.isPlaying { sfxPlayer.play() }
    }
}
