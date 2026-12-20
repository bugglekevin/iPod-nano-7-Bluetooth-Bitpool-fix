# NanoBitpool

A tiny [NanoApps](https://github.com/nfzerox/NanoApps) app for the iPod nano 7th generation that makes Bluetooth sound noticeably better on earbuds like the Samsung Galaxy Buds 2 Pro.

![Home screen](home-screen.jpg) ![App screen](app-screen.jpg)

## What it does

When the nano connects to a Bluetooth headset over A2DP (SBC codec), it lowers its SBC **maximum bitpool** to whatever the headset advertises. Some earbuds advertise a conservative maximum (the Galaxy Buds 2 Pro advertise 37), so the nano streams at roughly 237 kbps and the sound is thin and grainy.

The nano's own ceiling is 53, about 325 kbps, the usual "high quality" SBC setting. NanoBitpool removes the clamp so the nano keeps its 53 instead of dropping to the headset's lower value.

It is a one instruction RAM patch in the Bluetooth stack:

| Address | Original | Patched | Meaning |
|---|---|---|---|
| `0x082CDB9E` | `08 46` (`mov r0, r1`) | `00 bf` (`nop`) | stop `r0 = min(local, remote)` |

Before writing, the app checks that the 8 bytes `88 42 00 d9 08 46 d0 70` at `0x082CDB9A` match. If they don't, it shows **MISMATCH** and writes nothing.

## Requirements

* iPod nano 7th generation with **firmware 1.1.2** and NanoApps installed (the addresses are firmware specific)
* Bluetooth earbuds or headphones using A2DP with SBC that advertise a maximum bitpool below 53

## Install

1. Download `NanoBitpool.nanoapp.zip` from this repo (or from the Releases page) and unzip it.
2. Connect the nano to your computer in disk mode or with disk usage enabled.
3. Copy the `NanoBitpool.nanoapp` folder into the `Apps` folder of the nano.
4. Eject the nano. **NanoBitpool** appears on the home screen.

Or build it yourself: copy `nanobitpool.c`, `Makefile` and `Info.plist` into `NanoApps/apps/nanobitpool/` and run `./start install nanobitpool`.

## Use

The patch lives in RAM, so it is gone after every reboot of the nano, and the codec settings are only negotiated when the headset connects. Do this each time:

1. Pause music.
2. Turn Bluetooth **off**, then **on** in Settings. Keep the earbuds in their case and don't let them connect yet.
3. Open **NanoBitpool**. It should show **PATCHED**.
4. Tap **Undo**, then **Re-apply**, to make sure the patch is freshly applied.
5. Turn Bluetooth **off** and **on** again.
6. Select your earbuds by name in the Bluetooth list yourself. Don't let them connect on their own.
7. Play music.

If it doesn't work, force restart the nano (hold Sleep/Wake and Home until the Apple logo appears) and try again from step 1.

To go back to stock behavior, tap **Undo** in the app and reconnect your earbuds, or reboot the nano.

## Status and limits

* Tested on one nano (7th gen, firmware 1.1.2) with two pairs of Samsung Galaxy Buds 2 Pro. The improvement is based on listening. I couldn't capture the nano to earbuds link. Other earbuds are untested.
* What I could verify: with a Linux PC as the A2DP sink (sniffed with `btmon`), the nano configures SBC at 44.1 kHz and sends frames of 16 blocks and 8 subbands at the maximum bitpool the sink offers (53). That the nano normally lowers it to the headset's maximum comes from reading the firmware code, which takes the lower of the two values. It is not from a capture of the earbuds.
* The nano transmits SBC in **Stereo**, even when it negotiates Joint Stereo. A patch that only changes the advertised channel mode has no effect on the actual sound.
* Raising the bitpool above 53 is untested and cannot currently be done from the app.
* The code was found by reading a RAM dump by hand, without a disassembler. Treat it as experimental. The change is RAM only and undoable, but it is **use at your own risk**.

## Credits

Made by Kevin (Bugglekevin on GitHub). Firmware analysis and app code developed with the help of Claude (Anthropic). Testing and hardware work by Kevin.

Built on [NanoApps](https://github.com/nfzerox/NanoApps) (MIT) by nfzerox and contributors, and its SDK. Thanks to everyone who worked on the nano firmware tooling.

## License

MIT
