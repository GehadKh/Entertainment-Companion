# Games and local media on the SSD1306

## Mini Battle and From Now On

Wake XiaoZhi and say **“I wanna play the mini battle game.”** The assistant
calls `self.game.mini_battle`. From Now On (Battle 2) by Toby Fox loops
during play. Ask for “Mini Battle without music” to play silently. Say
**“Play From Now On by Toby Fox”** to hear the track once on its own through
`self.media.play_from_now_on`.

Press an arrow to start, then tap or hold the arrows to dodge. Your cat
automatically throws knives at the nearest enemy. An exclamation mark warns
you where a bat or ghost will appear. Contact costs one of your three hearts.
You have a moment to escape while the cat flashes.

Each defeat earns one point. Every ten defeats start a new wave and drop
a star. Collect it for about five seconds of rapid fire. The bar below the
score shows how much time is left. Reach 999 points to win.

## Tower Climb and Ever Higher

Wake XiaoZhi and say **“I wanna play the climbing tower game.”** The assistant
calls `self.game.tower_climb`. Ever Higher by Toby Fox loops while you play.
Ask for “Tower Climb without music” to play silently. Say **“Play Ever Higher
by Toby Fox”** for one standalone play through `self.media.play_ever_higher`.

Hold Up to climb or tap it to move one metre. Watch for a flashing warning
over a ladder and dodge left or right before the rock lands. Three hearts
represent your lives. The cup flashes briefly after a hit and cannot take
another hit during that time. Rocks fall faster as you climb and can arrive
in pairs. Your score is the highest point you reached, so going down and
back up earns no extra points. The summit is at 9,999 metres.

## Snake and SWORD

Wake XiaoZhi and say **“I wanna play a snake game.”** The assistant calls
`self.game.snake` to open the game. SWORD by Toby Fox loops while you play.
You can also ask for “Snake without music” or say “Play SWORD by Toby Fox”
to hear the instrumental once on its own through `self.media.play_sword`.

Press any arrow on the title screen to choose your first direction.
Eat an apple for one point. The snake speeds up every three points until
it reaches top speed. Avoid walls and your own tail.

## Game controls

Wire each normally open button between its GPIO and ground. Voice opens
each game. The arrows do nothing outside the games. All three instrumental
tracks play on their own without the singing animation.

| Button | GPIO | Mini Battle | Tower Climb | Snake |
| --- | --- | --- | --- | --- |
| Up | 10 | Move up | Climb | Move up |
| Down | 11 | Move down | Descend | Move down |
| Left | 12 | Move left | Dodge left | Move left |
| Right | 13 | Move right | Dodge right | Move right |

In any game, tap Action (GPIO 14) to pause, resume or retry after a round.
Tap BOOT (GPIO 0) to exit the visible game and stop its music.

The trophy shows your best score for the current game. Finishing, restarting,
exiting or switching games saves any new record.

Pausing with Action keeps the music playing. Saying the wake word pauses
the game and stops the music for chat. Ask to resume or exit the game, or
press Action when the paused game returns after chat. Resuming starts the
track over. A finished timer alert takes priority over Action while visible.

## Bad Apple

Wake XiaoZhi and say **“Play Bad Apple.”** The AI can call
`self.media.play_bad_apple` over the existing MCP connection. Say the wake word
again or tap BOOT once to interrupt playback and return to listening.

This feature uses the Bread Compact Wi-Fi board with the 128×64 SSD1306 and
default flash assets. The AI connection handles the request. The board reads
the video and soundtrack from flash during playback. The microphone stays
available for local wake-word detection. The converter reduces loud soundtracks
to leave room for your voice and prevent clipping. It keeps the original file
and the device's speaker volume setting unchanged.

## Rebuilding

1. Keep the Bad Apple video with sound here as `clip.mp4`, SWORD as `sword.mp3`,
   Ever Higher as `ever_higher.mp3` and From Now On (Battle 2) as
   `from_now_on.mp3`. Git ignores the media files. A fresh
   checkout needs its own copies. A game without its MP3 still works silently.
2. Build in ESP-IDF with FFmpeg and its libopus encoder on the build machine.
   The build converts the MP4 to 24 kHz mono Opus and a 128×64 monochrome frame
   every 60 ms. It measures the mono mix and applies a single gain for the
   whole clip, targeting at most −17 dBFS RMS and −3 dBFS peak before encoding.
   It preserves the picture's aspect ratio. The games use the same mono mix
   and gain limits. SWORD uses 48 kbps. Ever Higher and From Now On use
   40 kbps with trailing silence trimmed. Each track is stored once for
   both playback modes.
   The build checks the combined assets against the flash partition size.
3. Use the full **ESP-IDF Flash** action or `idf.py flash`. App-only flashing
   skips the assets partition. An erase is unnecessary.

If XiaoZhi answers in words without playing the video, check the serial monitor
for `Add tool: self.media.play_bad_apple` at startup. The connected assistant
must support device MCP tools and choose this tool. A later assets update can
replace the clip. Flash the project again to restore it.

To check interruption, start the clip and look for `Local playback wake word:
enabled` in the serial monitor. Say the wake word over the music. Look for
`Wake word detected` and ask a question. Play the clip again, tap BOOT and
ask a second question without ending the conversation. Both replies should
sound clear. If loud playback masks the wake word, try moving the microphone
farther from the speaker or reducing the speaker volume.
