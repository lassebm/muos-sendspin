"""Write pure test tones, on which clicks and dropouts are heard that music hides.

    python3 tools/sync/make_tones.py tone    # tone-44100.wav and tone-48000.wav

440 Hz, quiet (-18 dBFS): 5 s left, 5 s right, then both, faded so the tone itself never clicks. One
file for each sample rate the player takes. Serve them like the click track (make_clicks.py).
"""
import sys
import wave

import numpy as np

SECONDS = 120
FADE_S = 0.1


def main(prefix):
    for rate in (44100, 48000):
        t = np.arange(rate * SECONDS) / rate
        tone = np.sin(2 * np.pi * 440 * t) / 8
        a = np.zeros((len(t), 2))
        for start, end, channels in ((0, 5, [0]), (5, 10, [1]), (10, SECONDS, [0, 1])):
            fade = np.clip(np.minimum(t - start, end - t) / FADE_S, 0, 1)
            a[:, channels] += (tone * fade)[:, None]
        with wave.open(f"{prefix}-{rate}.wav", "wb") as w:
            w.setnchannels(2)
            w.setsampwidth(2)
            w.setframerate(rate)
            w.writeframes((a * 32767).round().astype("<i2").tobytes())


if __name__ == "__main__":
    main(sys.argv[1])
