# Auto Broadcast

On DJI Goggles 3 with firmware 01.00.1600, open **More → tinkerglass → Mods → RAW Stream**, choose **USB Annex B** and enable **Auto Broadcast**. The option is off by default. It takes effect on the next boot with Tinkerglass autostart and a USB profile that includes RNDIS.

Wait for the goggles to finish booting and confirm live video on the ground. Starting and stopping Broadcast briefly restarts DJI media. USB clients can access the unencrypted stream at `192.168.60.2:9100` without a password. The goggles also send [motor status](ARM.md) to the USB host.

The mod checks the initial Tinkerglass session, waits for the UI to render and checks the local USB address. It waits up to 12 seconds from initialization and refuses automatic launches after 40 seconds of uptime. If startup is skipped, start Broadcast manually on the ground.

The Broadcast switch controls the current stream. Stopping manually prevents another automatic start during this boot. Disable Auto Broadcast to cancel future starts. On Tinkerglass 0.5.0-dev-965db8e0, pressing BACK repeatedly during power-on can boot the stock DJI interface once without Tinkerglass.

Run `sh tests/boot.sh /path/to/tinkerglass/device/sdk` to simulate boot conditions on a host. These checks do not exercise DJI media startup on the goggles.
