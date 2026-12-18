# Voice controls on the 128×64 SSD1306

Wake XiaoZhi as usual. The connected assistant uses the device's MCP tools to
start or display a feature. After that the ESP32 keeps time locally, even if
Wi-Fi disconnects. The timer, stopwatch and count are independent and reset
on reboot.

| Feature | Try saying | Tap Action while visible |
| --- | --- | --- |
| Timer | “Set a timer for ten minutes.” “Add thirty seconds.” “How much time is left?” “Cancel the timer.” | Pause, resume or dismiss the finished timer |
| Stopwatch | “Start the stopwatch.” “Record a lap.” “Stop the stopwatch.” “Reset the stopwatch.” | Pause or resume |
| Counter | “Start a counter at five.” “Count up.” “Subtract three.” “Reset the counter.” | Add one |

Say “Hide the stopwatch” to restore the usual status line while timing
continues. Say “Show the stopwatch” to bring it back. The same commands work
with the other two features. The displayed feature controls what Action does.
Connect a normally open switch between GPIO 14 and ground. GPIOs 10–13
control [all three games](../../../local_media/README.md). When a game
is visible, Action controls it unless a finished timer banner is showing.

One countdown can run at a time, up to 24 hours. A new timer replaces it.
At zero, a three-second banner appears even during Bad Apple. A short chime
waits for the device and speaker to be idle. Dismissing a finished timer
cancels any pending chime. A stopwatch lap shows the interval since the last
lap for three seconds. Ask for the stopwatch status to hear the total time,
lap count and latest lap. The counter accepts values from −999999 to 999999.

For troubleshooting, look for `self.timer.control`, `self.stopwatch.control`
and `self.counter.control` in the startup log. Voice commands require a
backend that discovers and calls the device tools. Use a full project flash
when installing the [Bad Apple media assets](../../../local_media/README.md).
