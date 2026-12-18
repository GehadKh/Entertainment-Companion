"""Convert a local video into the two flash assets used by the 128x64 OLED player."""

import argparse
from pathlib import Path
import re
import subprocess
import tempfile


# Measure the same floating-point mono mix that goes to Opus. A stereo downmix
# can exceed full scale before it reaches the speaker's signed 16-bit decoder.
AUDIO_MIX = "aresample=24000:async=1:first_pts=0,aformat=sample_fmts=flt:channel_layouts=mono"


def clip_gain_db(source: Path) -> float:
    """Leave quiet clips alone and keep loud music near the level of the voice prompts."""
    stats = subprocess.run([
        "ffmpeg", "-nostdin", "-hide_banner", "-nostats", "-xerror", "-i", str(source),
        "-map", "0:a:0", "-af", AUDIO_MIX + ",astats=measure_perchannel=none:"
        "measure_overall=Peak_level+RMS_level", "-f", "null", "-",
    ], stderr=subprocess.PIPE, check=True)
    levels = dict(re.findall(rb"\] (Peak|RMS) level dB: (-?[\d.]+|-inf)", stats.stderr))
    if b"Peak" not in levels or b"RMS" not in levels:
        raise ValueError("FFmpeg did not report audio levels")
    # One fixed gain preserves the dynamics and timeline. Leave headroom for Opus peaks.
    return min(0.0, -17.0 - float(levels[b"RMS"]), -3.0 - float(levels[b"Peak"]))


def prepare(source: Path, output: Path) -> None:
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output) as work:
        audio = Path(work) / "clip.ogg"
        frames = Path(work) / "clip.frames"
        # One packed, MSB-first frame per 60 ms Opus packet. Both tracks use
        # the input timeline, including any initial offset between them.
        video_filter = (
            "fps=50/3:start_time=0,"
            "scale=128:64:force_original_aspect_ratio=decrease:flags=area,"
            "pad=128:64:(ow-iw)/2:(oh-ih)/2:black,"
            "format=gray,lut=y='if(gte(val,128),255,0)'"
        )
        gain = clip_gain_db(source)
        subprocess.run([
            "ffmpeg", "-nostdin", "-v", "error", "-xerror", "-i", str(source),
            "-map", "0:a:0", "-map_metadata", "-1",
            "-af", f"{AUDIO_MIX},volume={gain:.3f}dB", "-ac", "1", "-ar", "24000",
            "-c:a", "libopus", "-b:a", "64k", "-vbr", "off", "-frame_duration", "60",
            str(audio),
            "-map", "0:V:0", "-vf", video_filter, "-pix_fmt", "monob",
            "-f", "rawvideo", str(frames),
        ], check=True)
        size = frames.stat().st_size
        if not size or size % 1024 or not audio.stat().st_size:
            raise ValueError("Expected a video with audio and complete 128x64 frames")
        print(f"OLED clip: {size // 1024} frames, {audio.stat().st_size} bytes of Opus audio, "
              f"{gain:.1f} dB gain")
        audio.replace(output / audio.name)
        frames.replace(output / frames.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        prepare(args.source, args.output)
    except (OSError, subprocess.CalledProcessError, ValueError) as error:
        parser.exit(1, f"OLED clip conversion failed. Check FFmpeg with libopus and input tracks.\n{error}\n")
