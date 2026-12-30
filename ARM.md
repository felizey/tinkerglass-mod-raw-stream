# USB motor status

This recording aid was developed for AirView on DJI Goggles 3 with firmware 01.00.1600. It uses the same DJI UI getters as Tinkerglass's `mods/analog/stock_ui.c`. The worker posts reads of `IsUavConnected` and `IsMotorUp` to the UI thread via `core.display`. It sends no flight controller commands, relays no raw MSP data and opens no network listener.

While USB Annex B Broadcast is active, the goggles automatically send a 12-byte UDP datagram from `192.168.60.2:9101` to `192.168.60.1:9101` roughly every 200–300 ms. Each field is an unsigned 32-bit integer in network byte order.

| Offset | Field | Value |
|---|---|---|
| 0 | Magic | `0x41563141` |
| 4 | Sequence | Incrementing packet number |
| 8 | State | 0 unknown or disconnected, 1 connected with motors stopped, 2 connected with motors running |

AirView discards stale sequence numbers and expires the last reading after 950 ms. Treat missing data as unknown. Use a trusted USB host because the packets are unauthenticated and unencrypted. Video stays on TCP port 9100.

The development build used Android NDK r27d, Node.js 24 and Tinkerglass revision `965db8e0f1bdfcf77db052e134f747b8fa7cbd3c` with the Goggles 3 profile. See the [build instructions](README.md#build). From the Tinkerglass checkout, check the resulting archive with `pnpm tg dev check --release=out/tinkerglass-mod.zip --target=g3 --strict`.

Verify both motor states on the bench with your own goggles and flight controller before using them to trigger recording. Never rely on this value for safety or flight control.
