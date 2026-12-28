"""Convert Gemini MP3 clips to 16-bit PCM WAV for the game. No secrets."""
import os
import sys

import miniaudio

AUDIO_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Content", "HoldTheLine", "Audio")
NAMES = ["MenuMusic", "Drum", "Trumpet", "Victory", "Defeat"]


def convert(name):
    mp3 = os.path.join(AUDIO_DIR, name + ".mp3")
    wav = os.path.join(AUDIO_DIR, name + ".wav")
    if not os.path.isfile(mp3):
        print(f"SKIP {name} no-mp3")
        return False
    decoded = miniaudio.decode_file(mp3, output_format=miniaudio.SampleFormat.SIGNED16)
    channels = decoded.nchannels
    rate = decoded.sample_rate
    samples = decoded.samples
    if name in ("Drum", "Trumpet") and channels > 1:
        mono = []
        for index in range(0, len(samples), channels):
            total = 0
            for channel in range(channels):
                total += samples[index + channel]
            mono.append(int(total / channels))
        samples = mono
        channels = 1
    # Keep support loops short enough to sit under a marching line.
    if name in ("Drum", "Trumpet"):
        max_frames = int(rate * 8.0)
        samples = samples[: max_frames * channels]
    miniaudio.wav_write_file(wav, miniaudio.DecodedSoundFile(name, channels, rate, miniaudio.SampleFormat.SIGNED16, samples))
    print(f"OK {name} wav rate={rate} channels={channels} frames={len(samples) // channels}")
    return True


def main():
    ok = 0
    for name in NAMES:
        if convert(name):
            ok += 1
    print(f"CONVERTED {ok}")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
