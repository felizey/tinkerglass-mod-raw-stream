# Media recovery on session shutdown

**Known issue on Goggles 3, firmware 01.00.1600.** On the bench, selecting **System → Stop until reboot** with Broadcast active and then powering on an O4 Pro left only the OSD visible. This still occurred with the faster recovery code in the arm.2 development build. Rebooting the goggles restored live video.

Stop Broadcast manually on the ground before ending the Tinkerglass session. Wait for the operation to finish and verify live video. If recovery fails, reboot the goggles on the ground.

## Why timing matters

Logs from Tinkerglass 0.5.0-dev-965db8e0 show the supervisor terminating RAW Stream about three seconds after requesting shutdown. The logs cannot establish whether the display showed live video. The previous sequence waited two seconds after restoring the stock process before requesting LIVEVIEW. This could exhaust the supervisor's three-second budget.

During session shutdown the launcher now requests LIVEVIEW as soon as it verifies a stable stock PID. It retries after 150 ms and sends the control client's exit command earlier to flush buffered replies. It still requires both acknowledgements, checks that the decoder has been released and preserves the normal delay for manual stops.

The last completed recovery stage is written to `restore.log` in the mod's run directory. The value `liveview_ack` confirms the command was acknowledged. Only a visual check can confirm the picture returned. Slow decoder release or service startup can still exceed the supervisor timeout.

## Earlier simulated results

These are single runs from macOS using the same Binder and Android init stand-ins and a simulated 550 ms teardown and startup delay. The simulator allowed both versions to finish even after three seconds.

| Scenario | arm.1 | arm.2 |
|---|---:|---:|
| Immediate reply | 3283 ms | 1373 ms |
| Buffered reply and first LIVEVIEW attempt rejected | 5815 ms | 2631 ms |

Run `sh tests/session_stop.sh /path/to/tinkerglass/device/sdk` to exercise the handshake, retries, manual stop timing, incorrect IDLE reply, open decoder and missing media process. To compare with an earlier checkout, append `/path/to/previous/source legacy`.
