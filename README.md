# RAW stream unlocker

RAW stream unlocker is a Tinkerglass mod for DJI Goggles 3 (ZV902) running firmware **01.00.1600**, DJI build **10.00.67.17**. It uses the OpenG3 capture path to take the input to the goggles' wireless video decoder and serve it on **TCP port 9100** as **USB Annex B** or **MPEG-TS**. It detects H.264 or H.265 automatically and sends the encoded camera feed without re-encoding or adding the OSD. The camera and radio link determine the bitrate. Throughput above 60 Mbit/s is possible when the source and connection sustain it.

## Install and watch

1. Download [`tinkerglass-mod.zip` from Releases](https://github.com/felizey/raw-stream-unlocker/releases/latest). In the Tinkerglass 0.5.0 web app, turn on **Developer mode → Show and install untrusted mods**. Select **Add Mod from ZIP file**, choose the archive, and review the installation plan.
2. On the goggles, open **More → tinkerglass → Mods → RAW stream unlocker** and turn on **Broadcast**. Use the same switch to stop it. Start and stop the stream on the ground, since both operations briefly restart DJI's media service and interrupt the image. Capture requires a running Tinkerglass session with SELinux already in permissive mode. The mod leaves the SELinux setting alone.
3. For **Goggles Live**, select **Output → USB Annex B**. The mod listens on **192.168.60.2:9100** over USB RNDIS. In Goggles Live, select the native stream source. The goggles need to be showing the drone camera feed. If the mod reports **Enable USB RNDIS for Annex B**, switch the goggles to a USB profile that includes RNDIS and turn on **Broadcast** again.
4. For **OBS**, select **Output → MPEG-TS** and restart Broadcast. MPEG-TS listens on **127.0.0.1:9100 on the goggles** by default. For USB ADB access, run `adb forward tcp:9100 tcp:9100`. In OBS, add a **Media Source**, clear **Local File**, enter `tcp://127.0.0.1:9100`, and set the input format to `mpegts`. For a direct network connection, set **Listen IPv4** to the goggles' address on the intended interface and use that address in the player. Anyone who can reach the selected address and port can read the TCP stream.

The server supports up to four clients. If the source or codec changes, the server closes the existing connection so the player can reconnect. USB Annex B sends decoder parameters and frames as soon as they are available. MPEG-TS waits up to one second for a recovery point. With gradual decoder refresh (GDR), the time to a clean picture depends on the next refresh and on the player's decoder. **DJI HEVC picture order fix** enables OpenG3's POC renumbering for DJI low-delay HEVC when a player loses references between frames. It is off by default.

### Real View Wide

Starting in 0.1.3, stopping **Broadcast** in **Real View → wide** restores DJI's media service and then asks Tinkerglass to reload the goggles' UI. This recreates the video plane for Real View Wide. The image and menus may disappear briefly. The selected Real View mode is preserved.

The combination was tested on DJI Goggles 3 with a separate compatibility build of Real View Wide 0.6.1, which limits cropping to frames from the front cameras. With `wide` active, Goggles Live received H.264 at 1440×1080, 60 fps, and 63.7 Mbit/s. The drone image remained full and centered after Broadcast stopped.

If the drone image shifts after stopping the broadcast, turn off **Broadcast** and set **More → tinkerglass → Mods → Real View wide → Real View → stock**. On firmware 01.00.1600 with RAW stream unlocker 0.1.2, this restored the centered image. The next broadcast reached Goggles Live, and the image stayed centered after stopping it.

## Build

In a local checkout of Tinkerglass 0.5.0 with Node.js 24 or newer and Android NDK r25 or newer:

```sh
./tg dev pack --dir=/path/to/raw-stream-unlocker
```

The build writes `out/tinkerglass-mod.zip`. Install it through the Tinkerglass mod manager. Tinkerglass normally loads the module into `dji_glasses`. Capture starts only after the mod launches a separate media process from its menu. The launcher supervises its child process and restores DJI's media service when stopped or when it detects a startup failure. The mod leaves DJI's system files and encoder settings alone.

## Verification

- The mod was built with Android NDK r27 for AArch64/API 28. The offline Tinkerglass 0.5.0 planner accepted firmware 01.00.1600 and rejected 01.00.1500. The planner also accepted a persistent install with a local Tinkerglass 0.5.0 USB Fix build.
- On Linux, two TCP clients received synthetic H.264 and H.265 streams that FFmpeg decoded. The first client received about 71 Mbit/s in the test. The test covered late connections, disconnecting a slow client, and the HEVC picture-order option.
- Annex B delivered 240 synthetic frames each of H.264 and H.265 over TCP and decoded both at about 69 Mbit/s.
- With a mock `libwl_codec.so`, the preload forwarded each call to the original function, preserved its result and `errno`, copied eight frames and counted the overflow.
- On DJI Goggles 3 running 01.00.1600, Goggles Live decoded the H.264 Annex B feed over USB RNDIS at 1920×1080, 60 fps and 62.9 Mbit/s. H.265 was tested with synthetic video.

[OpenG3](https://github.com/LeZed97/OpenG3/tree/d2660cdddc95fb0a9857e6e72572a0cba6fa1bc2) · [Tinkerglass mod template](https://github.com/tinkerglass-org/tinkerglass-mod-template) · [Tested Tinkerglass revision](https://github.com/tinkerglass-org/tinkerglass/tree/ef18f68ed663575356add4a315b43fc0c0ea1f0b)
