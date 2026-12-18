import array
import math
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


CONVERTER = Path(__file__).resolve().parents[1] / "prepare_oled_media.py"


@unittest.skipUnless(shutil.which("ffmpeg"), "FFmpeg is optional for builds without a clip")
class OledMediaTest(unittest.TestCase):
    def test_instrumental_mp3_produces_a_single_mono_opus_track(self):
        encoders = subprocess.check_output(["ffmpeg", "-hide_banner", "-encoders"], text=True)
        if "libopus" not in encoders or "libmp3lame" not in encoders:
            self.skipTest("FFmpeg needs the libopus and libmp3lame encoders")
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "test.mp3"
            song = Path(tmp) / "assets" / "sword.ogg"
            subprocess.run([
                "ffmpeg", "-v", "error", "-f", "lavfi", "-i", "sine=660:duration=1",
                "-ac", "2", "-c:a", "libmp3lame", str(source),
            ], check=True)
            converter = CONVERTER.with_name("prepare_game_music.py")
            command = [sys.executable, converter, "sword", source, song]
            subprocess.run(command, check=True)
            self.assertEqual(list(song.parent.iterdir()), [song])
            audio = song.read_bytes()
            self.assertTrue(audio.startswith(b"OggS"))
            header = audio.index(b"OpusHead")
            self.assertEqual(audio[header + 9], 1)
            self.assertEqual(int.from_bytes(audio[header + 12:header + 16], "little"), 24000)
            source.write_bytes(b"invalid")
            self.assertNotEqual(subprocess.run(command, capture_output=True).returncode, 0)
            self.assertEqual(song.read_bytes(), audio)

    def test_40kbps_tracks_preserve_internal_rests_and_trim_only_the_tail(self):
        for track in ("ever_higher", "from_now_on"):
            with self.subTest(track=track):
                self.check_looping_track(track)

    def check_looping_track(self, track):
        encoders = subprocess.check_output(["ffmpeg", "-hide_banner", "-encoders"], text=True)
        if "libopus" not in encoders:
            self.skipTest("FFmpeg has no libopus encoder")
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "rests.wav"
            song = Path(tmp) / f"{track}.ogg"
            subprocess.run([
                "ffmpeg", "-v", "error", "-f", "lavfi", "-i",
                "sine=330:duration=4:sample_rate=24000,"
                "volume=0:enable='between(t,1,2)+gte(t,3)'", str(source),
            ], check=True)
            subprocess.run([sys.executable, CONVERTER.with_name("prepare_game_music.py"),
                            track, source, song], check=True)
            audio = song.read_bytes()
            header = audio.index(b"OpusHead")
            self.assertEqual(audio[header + 9], 1)
            self.assertEqual(int.from_bytes(audio[header + 12:header + 16], "little"), 24000)
            pcm = subprocess.check_output([
                "ffmpeg", "-v", "error", "-i", song, "-ar", "24000", "-f", "s16le", "-",
            ])
            seconds = len(pcm) / 48000
            self.assertAlmostEqual(seconds, 3.05, delta=0.08)
            self.assertAlmostEqual(len(audio) * 8 / seconds, 40000, delta=1800)
            for start, audible in [(0.3, True), (1.4, False), (2.5, True)]:
                segment = pcm[int(start * 48000):int((start + 0.2) * 48000)]
                self.assertEqual(any(segment), audible)

    def test_loud_stereo_clip_leaves_headroom_for_wake_word(self):
        encoders = subprocess.check_output(["ffmpeg", "-hide_banner", "-encoders"], text=True)
        if "libopus" not in encoders:
            self.skipTest("FFmpeg has no libopus encoder")
        with tempfile.TemporaryDirectory() as tmp:
            video = Path(tmp) / "loud.mkv"
            output = Path(tmp) / "oled"
            subprocess.run([
                "ffmpeg", "-v", "error", "-f", "lavfi", "-i",
                "color=black:size=128x64:duration=1", "-f", "lavfi", "-i",
                "sine=440:duration=1,volume=8", "-ac", "2",
                "-c:v", "ffv1", "-c:a", "pcm_s16le", str(video),
            ], check=True)
            subprocess.run([sys.executable, CONVERTER, video, output], check=True)
            pcm = subprocess.check_output([
                "ffmpeg", "-v", "error", "-i", output / "clip.ogg", "-ar", "24000",
                "-f", "f32le", "-",
            ])
            samples = array.array("f", pcm)
            if sys.byteorder != "little":
                samples.byteswap()
            self.assertAlmostEqual(len(samples), 24000, delta=1)
            self.assertLess(max(map(abs, samples)), 1.0)
            rms_db = 10 * math.log10(sum(s * s for s in samples) / len(samples))
            self.assertAlmostEqual(rms_db, -17, delta=1)

    def test_frame_packing_and_audio(self):
        encoders = subprocess.check_output(["ffmpeg", "-hide_banner", "-encoders"], text=True)
        if "libopus" not in encoders:
            self.skipTest("FFmpeg has no libopus encoder")
        with tempfile.TemporaryDirectory() as tmp:
            video = Path(tmp) / "test.mkv"
            output = Path(tmp) / "oled"
            subprocess.run([
                "ffmpeg", "-v", "error", "-f", "lavfi", "-i",
                "color=white:size=160x120:rate=25:duration=0.6",
                "-f", "lavfi", "-i", "sine=440:duration=0.6",
                "-c:v", "ffv1", "-c:a", "pcm_s16le", str(video),
            ], check=True)
            subprocess.run([sys.executable, CONVERTER, video, output], check=True)
            frames = (output / "clip.frames").read_bytes()
            # 4:3 fills 85 of 128 columns, with 21 dark pixels on the left.
            row = bytes.fromhex("00 00 07 ff ff ff ff ff ff ff ff ff ff c0 00 00")
            self.assertEqual(frames, row * 64 * 10)
            audio = (output / "clip.ogg").read_bytes()
            self.assertTrue(audio.startswith(b"OggS"))
            header = audio.index(b"OpusHead")
            self.assertEqual(audio[header + 9], 1)
            self.assertEqual(int.from_bytes(audio[header + 12:header + 16], "little"), 24000)

            # A file with only audio cannot replace a working video pair.
            result = subprocess.run([sys.executable, CONVERTER, output / "clip.ogg", output],
                                    capture_output=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual((output / "clip.frames").read_bytes(), frames)
            self.assertEqual((output / "clip.ogg").read_bytes(), audio)
