# Measuring sync against another Sendspin player

Ears can't resolve offsets under about 10 ms, so measure with a microphone instead. The scripts need
Python 3 with numpy; recording uses ffmpeg.

1. Generate and serve a click track (`make_clicks.py`), then play it in Music Assistant on a group
   of this player and a reference player (e.g. a Home Assistant Voice).
2. Record from a mic near both speakers:
   `ffmpeg -f avfoundation -i ":0" -t 10 -ac 1 -ar 48000 rec.wav` (macOS; `-f alsa` on Linux).
3. `python3 tools/sync/measure.py rec.wav`. This prints the gap between the two arrivals of each click.
4. Which speaker came first is ambiguous, so shift this player's latency by a known amount and
   measure again. `kill -USR1 <pid>` adds 10 ms (plays earlier) and `kill -USR2` subtracts 10 ms.
   With shifts of +30 and -30 ms, offset = (gap(+30)² - gap(-30)²) / 120. A positive offset means this
   player is ahead. It should match the unshifted gap, except that gaps under 3 ms can't be told apart
   from a single click. Shift back to 0 afterwards: the tuning is saved.

Each metre of extra distance from the mic to one speaker adds 2.9 ms; keep both at the same
distance or subtract it.

To find a platform's output latency below SDL (`--audio-os-latency`), measure with the latency
tuning at 0 and subtract the offset from the current value until the offset is about 0. That's
how the 25 ms default on muOS was found; with it, and with CoreAudio's own report on macOS, this
player is within about 2 ms of a Home Assistant Voice.

## Listening for clicks and dropouts

Play the tones from `make_tones.py`: a pure tone gives away what music hides. Very faint clicks,
about one a second, are normal: the SDK keeps in sync by inserting or dropping single frames.
Anything louder or longer isn't; look for "Lost sync" in the log.
