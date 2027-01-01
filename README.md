# Click Wave

Off-grid text messages on an iPod Classic. Click Wave puts a small MeshCore
LoRa node inside the iPod, wired to the dock connector's serial pins, plus a
Rockbox plugin for reading and sending messages with the click wheel.

Made for the iPod 5th gen. The 7th gen code is included, but its wiring isn't
worked out yet (below). Project page: https://meshmayhem.org/ClickWave

![Click Wave inbox, reply list, message menu and main menu](images/screens.png)

*Simulator screenshots with made-up messages.*

**Status: experimental.** It works in the Rockbox simulator with a pretend
node, and the node firmware compiles. Nobody has run either on a real iPod or a
real radio yet, and the case hasn't been printed. Back up your iPod first, and
read [Battery safety](#battery-safety) before you open it.

## What's here

| File | What it is |
|---|---|
| `firmware/click-wave.patch` | Everything for Rockbox: dock port access, the plugin, simulator support |
| `node/platformio.local.ini` | MeshCore build for the node: Bluetooth plus dock serial |
| `test/` | Protocol tests, and a pretend node for the simulator |

The iPod package, `click-wave-ipod5g.zip`, and the node firmware,
`click-wave-node.bin`, are on the
[Releases page](https://github.com/notoryxappdev/click-wave/releases).

## 1. The node

You need:

- A Seeed XIAO ESP32-S3 + Wio-SX1262 **kit**
- A flat, stick-on antenna for your region's frequency that fits the kit's
  antenna connector
- A protected 3.7 V LiPo with a small plug, and the matching socket. The case
  has room for one up to 4 x 30 x 40 mm (size 403040).
- Two 1 kOhm resistors, thin wire, heat-shrink and a multimeter
- A flash storage board in the iPod in place of the hard drive. The case is
  being designed around the [iFlash Solo](https://www.iflash.xyz/store/iflash-solo/).

Wait for the finished case before you buy parts to fit it, because sizes may
change.

1. Get `click-wave-node.bin` from the
   [Releases page](https://github.com/notoryxappdev/click-wave/releases).
2. Attach the antenna, plug the board in by USB, and load it (this
   replaces the firmware that's on it):

   ```
   pip install esptool
   esptool.py --chip esp32s3 write_flash 0x0 click-wave-node.bin
   ```

3. Connect with the MeshCore phone app (the PIN should be `123456` if the node
   has no screen) and **set the radio settings for your
   region**. The default frequency, 869.618 MHz, is for Europe.
4. Check that it can talk to your local mesh, then disconnect the phone.

Use the phone or the iPod, not both at once: the node sends its replies to
both, and each message is handed out only once.

Never power the node without its antenna.

To build it yourself, get the
[MeshCore 1.19.0 source](https://github.com/meshcore-dev/MeshCore/tree/companion-v1.19.0),
copy `node/platformio.local.ini` into its top folder and run
`pio run -e click_wave -t upload`.

## 2. Wiring

| iPod dock connector | XIAO |
|---|---|
| Pin 12, iPod TX | D7 (RX), through 1 kOhm |
| Pin 13, iPod RX | D6 (TX), through 1 kOhm |
| Pin 1 or 2, ground | GND |

- **Unplug and remove the iPod's battery before you solder.** Inside the iPod,
  the wires go to the back of the dock connector. You don't need a dock
  breakout for that, but one is handy for trying the wiring on a desk first.
- Pin numbers are from published pinouts, and pins can be numbered from either
  end. With the battery out, use a multimeter to check that the pin you think
  is ground has continuity to the iPod's original metal back or another known
  ground.
- Both sides use 3.3 V. The resistors limit current when only one is on.
- Power the node from its own battery. Don't connect any dock power pins.
- Put heat-shrink over both resistors and each dock joint. Power pins are close
  by.

**7th gen:** its port only turns on when it senses an accessory. Which pin or
resistor triggers that still has to be worked out.

## The case

**In design, not ready to build.** A deeper plastic back is meant to hold
everything inside the iPod. It has only been checked on screen, several part
sizes are still estimates, and its files aren't available yet.

![Exploded drawing of the case: storage board, iPod battery, shelf, radio boards and their battery, flat antenna, and the deep back](images/case.png)

*Simplified drawing. Dark gray: flash storage board. Yellow: iPod battery. Blue:
printed shelf and battery cover. Green: radio boards. Gray block: radio battery.
Orange: flat antenna. The iPod's own jack, switch and cables aren't shown.*

- The back is 16.5 mm deep. The thick back it's based on is 12.3 mm.
- The headphone, hold switch and dock openings stay where they were. The radio's
  USB-C port comes out of the long side.
- It's drawn around a 2000 mAh "square" iPod battery, about 5 x 40 x 45 mm.
- It prints as three parts in PETG, about 27 g, with no supports. Carbon- or
  metal-filled filament can block the radio.
- Range is unknown. The antenna sits close to a battery and metal, which will
  probably shorten it.

Still to do: print a test copy, measure the real parts, and add supports that
hold the storage board away from the battery.

## Battery safety

Two lithium batteries share one closed case. A pierced, crushed or shorted
battery can catch fire, and a plastic case won't contain it. This design has had
no safety testing. Have someone qualified look over your build before you use it.

- Solder with both batteries out. Solder the socket to the radio board, check +
  and - with a multimeter, and plug its battery in last.
- Keep hard edges off the batteries. Never press the case closed on one, and stop
  using any battery that looks puffy.
- Charge each battery outside the case the first time, on a surface that won't
  burn, and stay with it.
- Don't use PLA for the case. It can soften in a hot car.
- Before you fly, unplug the radio's battery or turn off transmitting. There's no
  off switch.

## 3. Rockbox

### Install the ready-made package (5th gen only)

1. Connect the iPod in disk mode and copy its hidden `.rockbox` folder to your
   Mac as a backup.
2. Merge the package into it, with your iPod's name in place of `IPOD`:

   ```
   unzip -o click-wave-ipod5g.zip -d /Volumes/IPOD
   ```

   Don't drag the folder over in Finder: that replaces `.rockbox` and loses your
   settings, themes and fonts.
3. Eject the iPod and restart it.

If something goes wrong, put the backup of `.rockbox` back. If Rockbox won't
start, hold Menu + Select to restart, then hold Select + Play for disk mode.

### Or build it yourself

Made against Rockbox `01195fb32263ae82feac92ba58f836f60d620e59`. You need Rockbox's own ARM compiler, which
`tools/rockboxdev.sh` downloads and builds (choose `a` for ARM).

```
git clone https://github.com/Rockbox/rockbox.git && cd rockbox
git checkout 01195fb32263ae82feac92ba58f836f60d620e59
git apply /path/to/click-wave.patch
mkdir build && cd build
../tools/configure --target=ipodvideo --type=n
make -j8 && make zip
```

One build works for all 5th gen sizes.

Then install `rockbox.zip` as above.
The whole build is needed, not only the plugin. To go back, install normal
Rockbox again. The bootloader isn't touched.

## Using it

Plugins > Applications > clickwave

| Button | Does |
|---|---|
| Wheel | Move |
| Select | Open a message: reply, view, delete |
| Menu, or hold Select | New message, announce, clock, quit |
| Left | Back / quit |

- Canned replies are in `/.rockbox/clickwave/replies.txt`, one per line, 20 at
  most.
- The last 200 messages are kept, and saved 30 seconds after a change and when
  you quit.
- Messages only arrive while the plugin is open. The node holds on to them
  until then. Music should keep playing.
- Dock remotes and similar accessories don't work while the plugin is open.
- The node forgets the time when it loses power. The plugin offers to set it.

## Trying it without hardware

Run `python3 test/fake_node.py`, then open the plugin in a Rockbox simulator
build (`--type=s`). Lines typed into the fake node arrive as messages.

To run the protocol tests, with `R` as the patched Rockbox sources and `M` as
the MeshCore sources:

```
cd test; P=$R/apps/plugins/clickwave
cc -DMC_HOST_TEST -c $P/mc_client.c -o /tmp/mc_client.o
c++ -std=c++17 -I. -I$M/src -I$P test_client.cpp $M/src/helpers/ArduinoSerialInterface.cpp /tmp/mc_client.o -o /tmp/test_client
/tmp/test_client
```

<!-- disclaimer:start -->
## Disclaimer

### Radio use and FCC rules

The Click Wave node is firmware that makes a radio transmit. Installing it can change how the radio behaves, and a device's equipment authorization may not cover it with this firmware. This firmware is not FCC certified, doesn't grant a license and doesn't decide whether a setting is legal. You are responsible for what your radio transmits. Before you transmit, check your exact radio, antenna, firmware, settings and region against the manufacturer's instructions and the rules that apply to you.

- **United States, license-free use (FCC Part 15):** check the equipment authorization for your device and follow its conditions on antenna, power, installation and RF exposure. Being inside 902–928 MHz doesn't make every radio, antenna, power level, bandwidth or operating mode legal. Part 15 devices must not cause harmful interference and must accept any they receive. If the FCC tells you to stop because of harmful interference, stop until it is fixed.
- **Amateur radio (FCC Part 97):** if you operate under amateur rules instead, you need the right license and must follow the rules on bands, station identification and permitted traffic. Messages encoded to obscure their meaning are restricted, so don't assume that mesh encryption is allowed on amateur bands.
- **Outside the United States:** follow your own regulator. Frequencies, power, antenna limits, permitted modes and duty-cycle limits differ, so don't copy settings from another country without checking.

Official references: [FCC equipment authorization search](https://apps.fcc.gov/oetcf/eas/reports/GenericSearch.cfm), [47 CFR § 15.5 (Part 15 conditions)](https://www.ecfr.gov/current/title-47/section-15.5), [§ 15.203 (antennas)](https://www.ecfr.gov/current/title-47/section-15.203), [§ 15.247 (spread-spectrum and digitally modulated devices)](https://www.ecfr.gov/current/title-47/section-15.247) and [§ 97.113 (prohibited amateur transmissions)](https://www.ecfr.gov/current/title-47/section-97.113). This is general information, not legal advice or a ruling on your equipment.

### Privacy and limits

- **Off-grid doesn't mean anonymous.** Public channels, node names, adverts and shared positions can be seen by anyone in range, and online too if a node that hears them passes them on. Before you share an export, log or screenshot, take out private messages, node IDs, addresses, locations and keys.
- **Opening an iPod is risky.** Lithium batteries can catch fire if they are cut, bent or shorted. Read [Battery safety](#battery-safety) first and back up your iPod. You do this at your own risk.
- **Never built for real.** It works in a simulator and the node firmware compiles. Nobody has run either on a real iPod or radio yet.
- **Not for emergencies or life safety.** Delivery and range are never guaranteed. Carry another way to call for help, such as a phone, a satellite messenger or a locator beacon.
<!-- disclaimer:end -->

## License and credits

GPL version 2 or later, the same as Rockbox. See `LICENSE`. The Rockbox source
for each release is attached to it. The node firmware is unmodified MeshCore
1.19.0 (MIT license) with the settings in `node/`.

The case is based on
[iPod Classic Thick back](https://www.thingiverse.com/thing:4970296) by
Pendleton115, a remix of a back by DIANEXIS, used under
[Creative Commons Attribution](https://creativecommons.org/licenses/by/4.0/). It
was made deeper, with thicker walls and places for the radio, batteries and
antenna. `images/case.png` shows it and is under the same license.

Built on [Rockbox](https://www.rockbox.org/) and made to talk to
[MeshCore](https://meshcore.io/). Click Wave isn't affiliated with or endorsed
by Apple, Rockbox or MeshCore. iPod is a trademark of Apple Inc.

This project was made with substantial help from generative AI (Anthropic's
Claude).
