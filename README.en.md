# Desk Buddy

**English** · [简体中文](README.md)

A little desk toy for quick breaks. Roll the dice, pick lunch, or count down to quitting time.

Desk Buddy runs on the Waveshare ESP32-S3-Touch-AMOLED-2.16 and works offline for everyday use. The firmware supports English and Simplified Chinese. [Board documentation](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16)

<p align="center">
  <a href="docs/assets/desk-buddy-cover.webp"><img src="docs/assets/desk-buddy-cover.webp" width="760" alt="From left to right, the Desk Buddy home screen, dashboard, Wooden Fish, and Random Lab" /></a>
</p>

## What you can do

- **Random Lab.** Pick a meal, draw an answer, flip a coin, roll dice, or generate a random number. Tap or shake to get a result.
- **Wooden Fish.** Tap to hear a wooden knock and earn one merit point. The on-screen instrument is inspired by the wooden fish used in Buddhist chanting. [About the wooden fish](https://www.metmuseum.org/art/collection/search/505614)
- **Daily Fortune.** Get a daily break rating, a lucky color, a do and a don't, and a short fortune.
- **2048.** Swipe to merge tiles. The game saves your progress and best score.
- **Chinese Family Terms.** Look up the Chinese term for a family relationship. For example, 舅舅 (jiùjiu) is what you call your mother's brother.
- **Time Tools.** Check the clock, run a Pomodoro timer, or count down to the start or end of your workday.
- **Settings.** Adjust brightness, volume, screen timeouts, and shake sensitivity. Choose a language and time zone or set the clock.

## Controls

From the home screen, swipe right to see the dashboard with the clock, workday countdown, and daily fortune. Swipe left to open Settings. In an app, swipe up from the bottom edge to return home.

| Top button | Press | Hold |
| --- | --- | --- |
| Left | Go back or switch pages | Mute or unmute |
| Middle | Turn the screen on or off | Open the power menu |
| Right | Open Wooden Fish from home, knock in Wooden Fish, or run the selected tool in Random Lab | Open Settings |

## Change the language

On first startup or after a factory reset, tap **English** or **简体中文**. The button guide opens in your chosen language. Tap **Got it** or **知道了，开始使用** to go home. Future startups go straight to the home screen.

To switch languages later, open **Settings** and choose **English** or **中文** at the bottom. Desk Buddy saves your choice and restarts. The device menus and phone setup page use the selected language.

## Set the clock

1. Open **Settings** (系统设置), then **Time & Sync** (时间与校时). To set up a new device, tap **Set up by phone** (手机扫码配网 / 校时).
2. Scan the QR code with your phone's camera and join the open `DeskBuddy-XXXX` Wi-Fi network. If the setup page does not open automatically, go to [the setup page](http://192.168.4.1/) in your phone's browser while connected to the hotspot.
3. Tap **Sync Phone Time** (同步手机时间). To set up network sync, enter your 2.4 GHz Wi-Fi details and tap **Connect & Sync** (连接并校时).

Choose **Settings → Time & Sync → Time zone** to change the default UTC+08:00 offset. Adjust it by an hour or 15 minutes, check the local date and time, then tap **Save time zone**. The clock, workday countdown, and daily fortune follow the selected offset. Changing languages keeps your time zone. Adjust the offset manually for daylight saving time.

## Install the firmware

This firmware targets the Waveshare ESP32-S3-Touch-AMOLED-2.16.

Flashing the merged image clears Desk Buddy settings and saves. To keep them during an upgrade, use the split release package and flash the partition table and the other files at the offsets in `manifest.json`. Leave full flash erasure disabled.

- **Browser flasher.** Connect the board over USB and follow the flashing prompts. [Desk Buddy on Waveshare Hub](https://hub.waveshare.net/projects/WS-G6EE99MA)
- **Command line.** Download the merged image. With `esptool` installed, run the command below. Replace `PORT` with your board's serial port and `VERSION` with the version in the filename. [GitHub Releases](https://github.com/Waveshare-wulu/desk-buddy/releases)

```sh
python -m esptool --chip esp32s3 --port PORT write-flash 0x0 desk-buddy-VERSION-esp32-s3-touch-amoled-2.16-merged.bin
```

## Build from source

Activate ESP-IDF v6.1 with the ESP-IDF Installation Manager (EIM). From the repository root, run the following commands with your board's serial port in place of `PORT`. [ESP-IDF v6.1 setup guide](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32s3/get-started/index.html)

```sh
idf.py build
idf.py -p PORT flash monitor
```

Read more about the firmware and test workflow in the Chinese project docs. [Architecture](docs/ARCHITECTURE.md) · [Testing](docs/TESTING.md)

## License

Desk Buddy is licensed under Apache-2.0. [License](LICENSE) · [Third-party software and fonts](docs/THIRD_PARTY.md)
