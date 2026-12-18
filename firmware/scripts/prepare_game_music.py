"""Prepare a game soundtrack for the local Opus player."""

import argparse
from pathlib import Path
import subprocess
import tempfile

from prepare_oled_media import AUDIO_MIX, clip_gain_db


def prepare(source: Path, output: Path, track: str) -> None:
    gain = clip_gain_db(source)
    filters = f"{AUDIO_MIX},volume={gain:.3f}dB"
    bitrate = "48k"
    if track in ("ever_higher", "from_now_on"):
        bitrate = "40k"
        # Trim only the silent tail for looping. Preserve the opening and any
        # quiet passages within the music. Leave a short margin after the fade.
        filters += (",areverse,silenceremove=start_periods=1:start_threshold=-90dB:"
                    "start_silence=0.04:detection=peak,areverse")
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        song = Path(tmp) / f"{track}.ogg"
        subprocess.run([
            "ffmpeg", "-nostdin", "-v", "error", "-xerror", "-i", str(source),
            "-map", "0:a:0", "-map_metadata", "-1",
            "-af", filters, "-ac", "1", "-ar", "24000",
            "-c:a", "libopus", "-b:a", bitrate, "-vbr", "off", "-frame_duration", "60",
            str(song),
        ], check=True)
        if not song.stat().st_size:
            raise ValueError(f"Empty {track} track")
        print(f"{track}: {song.stat().st_size} bytes, {bitrate} bps, {gain:.1f} dB gain")
        song.replace(output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("track", choices=("sword", "ever_higher", "from_now_on"))
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        prepare(args.source, args.output, args.track)
    except (OSError, subprocess.CalledProcessError, ValueError) as error:
        parser.exit(1, f"{args.track} conversion failed: {error}\n")
