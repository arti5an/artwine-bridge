# Artwine Bridge

Artwine Bridge connects Windows music software running in Wine to USB hardware on Linux.

Arturia's software (MiniFreak V, Arturia Software Center and others) has no Linux version. It runs
in Wine, but Wine can't pass USB hardware such as the MiniFreak through to it. MIDI playing works,
but **Link / Sync**, preset transfer and firmware updates don't.

The reason: the software talks to the hardware through `libusb.dll`, which on Windows relies on
WinUSB drivers. Wine has no WinUSB, so the software never finds the device. Artwine Bridge replaces
that `libusb.dll` with one that forwards each call to the Linux libusb already on your system.
Neither the software nor the synth's firmware is changed.

```
MiniFreak V.exe ──► libusb.dll (Artwine, Windows side)
                        │  Wine unix call
                        ▼
                    artwine.so (Linux side) ──► libusb-1.0 ──► USB ──► MiniFreak
```

> **Unofficial and unsupported.** Use it at your own risk. Artwine Bridge isn't affiliated with or
> endorsed by Arturia, Wine or anyone else. See [Disclaimer](#disclaimer).

## Status

**Works**

| Setup | Result |
| --- | --- |
| MiniFreak V 5.1.1 standalone with MiniFreak firmware 5.0 | Sync works |
| MiniFreak V VST3 in REAPER, [vstbridge](https://github.com/rations/vstbridge) 0.0.5 | Sync works |
| MiniFreak V VST3 in REAPER, yabridge nightly 5.1.1-72-g7529c2d6 | Sync works, plays, window takes clicks ([details](#yabridge-and-vstbridge)) |
| MiniFreak V VST3 in Ardour 9.10, same yabridge nightly | Sync works, plays ([details](#yabridge-and-vstbridge)) |
| Arturia Software Center 2.13 agent | Loads and sees devices |
| Firmware update 5.0 → 5.0.1 from MiniFreak V 5.1.1 | Worked once, with false errors ([details](#firmware-updates)) |

**Partly works or untested**

| Setup | Result |
| --- | --- |
| Turning the synth off and on while MiniFreak V is linked | MiniFreak V reconnects, then shows "Update required". Restart MiniFreak V to link again ([details](#known-issues)) |
| libusb 1.0.27 to 1.0.29 (Ubuntu 24.04, Fedora 44 without updates, Flatpak runtimes) | Probably works: tested only with the fallback forced on a newer libusb ([details](#older-libusb)) |
| Bottles 67.7 (Flatpak) with a Wine 11.2+ runner | Probably works: the bridge loads and sees USB devices with a kron4ek wine-11.22 staging runner, tested in a VM without an Arturia device. The default runner (soda 11.0) is too old |

**Doesn't work**

| Setup | Result |
| --- | --- |
| yabridge 5.1.1 (latest release) on Wine 9.22 or newer | The bridge works, but the plugin window ignores mouse clicks ([workarounds](#yabridge-511-ignores-mouse-clicks)) |
| MIDI Control Center (BeatStep Pro and other controllers) | Can't be bridged: libusb is built into the program, and it finds devices through Windows device APIs that Wine doesn't provide |

## Requirements

- **Wine 11.2 or newer** with a 64-bit prefix. Older Wine loads the bridge, but the app sees no
  hardware. `wine --version` shows your version, and `artwine-bridge install` warns if it's too old.
  - **Works:** Arch's `wine` and `wine-staging`; Nobara 44 (wine-staging 11.17); WineHQ's
    `winehq-devel` and `winehq-staging` on Fedora, Ubuntu and Debian. Tested with 11.2 to 11.23.
  - **Too old:** WineHQ stable (11.0), Ubuntu 24.04's Wine (9.0) and Bottles' default runner
    (soda 11.0). Wine 12.0, the next stable release, should work but isn't out yet.
  - **Bottles:** in the bottle's settings, choose a runner with Wine 11.2 or newer, for example a
    kron4ek wine-11.x staging runner.
- **The Arturia app**, already installed in that Wine prefix (for example MiniFreak V through Arturia
  Software Center).
- **libusb 1.0.27 or newer.** 1.0.30 or newer is best; with 1.0.27 to 1.0.29 the bridge uses its
  own [fallback](#older-libusb).

  | Distribution | Package | Check with |
  | --- | --- | --- |
  | Arch | `libusb` | `pacman -Q libusb` |
  | Fedora, Nobara | `libusb1` (not `libusb`, which is the old 0.1 library) | `rpm -q libusb1` |
  | Debian, Ubuntu | `libusb-1.0-0` | `dpkg -s libusb-1.0-0` |

## Install

Type the commands below in a terminal (Konsole on KDE, Console or Terminal on GNOME). Text after
`#` is a comment; you don't need to type it.

1. **Download.** First remove any earlier Artwine Bridge download, so the commands below find only
   the new one:

   ```sh
   rm -rf ~/Downloads/artwine-bridge-*
   ```

   Download `artwine-bridge-<version>-x86_64.tar.gz` from the
   [latest release](https://github.com/ostropunk/artwine-bridge/releases/latest) into `~/Downloads`,
   then unpack it and go into the new folder:

   ```sh
   cd ~/Downloads
   tar xzf artwine-bridge-*-x86_64.tar.gz
   cd artwine-bridge-*/
   ```

2. **Install.** No compiler is needed:

   ```sh
   sudo ./install.sh
   ```

   `sudo` asks for your password; nothing shows while you type, which is normal. The script installs
   to `/usr/local`, plus a udev rule in `/etc/udev/rules.d` that lets your user open the device.
   It should end with **"Artwine Bridge installed in /usr/local"**. If it stops earlier, it says why,
   usually that libusb is missing or too old (see [Requirements](#requirements)). Fix that and run
   it again.

3. **Connect the synth** with a USB cable and turn it on. If it was already connected, unplug it and
   plug it back in so the new udev rule applies. Then check that you can reach it:

   ```sh
   artwine-bridge devices
   ```

   | Output | Meaning |
   | --- | --- |
   | `ok         1c75:0602 MiniFreak` | Ready |
   | `no access` | Unplug and replug the device, then try again |
   | `no Arturia USB device found` | Check the cable and that the device is on |

4. **Bridge your Arturia apps:**

   ```sh
   artwine-bridge install
   ```

   This bridges every Arturia app in `~/.wine`, Wine's default prefix. If the app is in another
   prefix (your own `WINEPREFIX` or a Lutris prefix), add `--prefix /path/to/that/prefix`. Each line
   should say `bridged`.

5. **Restart the Arturia app.** Close it if it's running, then start it from your app menu, or for
   example with:

   ```sh
   wine "C:\Program Files\Arturia\MiniFreak V\MiniFreak V.exe"
   ```

**Uninstall:** run `artwine-bridge uninstall` (puts the original DLLs back), then
`sudo ./install.sh --uninstall` from the unpacked folder.

### Build it yourself

You need `mingw-w64-gcc`, `gcc`, `make`, `pkg-config`, the libusb headers, and Wine's
`x86_64-windows` import libraries (`libwinecrt0.a`, `libntdll.a`):

- **Arch:** `sudo pacman -S --needed mingw-w64-gcc base-devel libusb wine`
- **Fedora/Nobara with Fedora's Wine:** `sudo dnf install mingw64-gcc gcc make pkgconf libusb1-devel wine-devel`
- **Fedora/Nobara with WineHQ's Wine** (`/opt/wine-staging` and similar): the same without
  `wine-devel`. WineHQ's package already includes the libraries, and Fedora's `wine-devel`
  conflicts with it.

`make` finds the Wine libraries itself. If it can't, run `make WINELIB=/path/to/wine/x86_64-windows`.
Don't use the `.a` files in `x86_64-unix` instead: they have the same names but are the wrong kind.

```sh
make
sudo make install            # or build the PKGBUILD in packaging/arch
sudo udevadm control --reload
```

Then continue with [step 3 of Install](#install).

## Usage

```
artwine-bridge [--prefix DIR] [--no-auto] status | install | uninstall | check | auto [on|off] | devices
```

| Command | What it does |
| --- | --- |
| `status` | Lists every libusb DLL in the prefix as `original`, `bridged`, `outdated` or `broken` |
| `install` | Bridges them, keeping each original next to it as `libusb.dll.orig`. Safe to run again. On systems with systemd it also turns on `auto`, unless you pass `--no-auto` or have run `auto off` |
| `uninstall` | Puts the originals back and removes the `auto` units |
| `check` | Lists libusb functions an app uses that the bridge doesn't provide yet. Run it after app updates: an app that calls a missing function may crash instead of reporting an error |
| `auto` | Re-runs `install` whenever an app update replaces a bridged DLL, which Arturia's installers do on every update (uses a systemd user path unit). On by default. `auto off` turns it off and is remembered by later installs; `auto on` turns it back on; `auto` alone shows the setting |
| `devices` | Shows Arturia USB devices and whether your user can open them |

The prefix is `$WINEPREFIX`, or `~/.wine` if that isn't set.

## yabridge and vstbridge

[yabridge](https://github.com/robbert-vdh/yabridge) runs Windows VST plugins in Linux DAWs. The
MiniFreak V plugin loads the same `C:\ProgramData\Arturia\Shared\x64\libusb.dll` as the standalone
app, so bridging yabridge's prefix is enough:

```sh
artwine-bridge --prefix <yabridge prefix> install
```

- **One at a time.** Only one process can hold the synth's sync interface. Close the standalone app
  before you open the plugin, as on Windows.
- **Synth on first.** Turn the synth on before you start the DAW or add MiniFreak V. In one test, a
  synth turned on after the plugin had loaded didn't link until REAPER was restarted.
- **Ardour.** Ardour 9.10 didn't scan for VST3 plugins on its own on a fresh setup. If MiniFreak V
  isn't in its plugin list, open **Window → Plugin Manager** and click **Re-scan All**. Restart
  Ardour if it still doesn't appear.
- **REAPER.** REAPER lists each VST3 filename only once, so don't keep yabridge's and vstbridge's
  copies of the same plugin in `~/.vst3` at the same time.

### yabridge 5.1.1 ignores mouse clicks

With yabridge 5.1.1, the latest release, on Wine 9.22 or newer, plugin windows draw but don't
respond to the mouse ([yabridge#432](https://github.com/robbert-vdh/yabridge/issues/432)). This
isn't caused by Artwine Bridge, and yabridge's development version fixes it. Use one of these
instead:

- **A yabridge nightly build.** Tested with 5.1.1-72-g7529c2d6 on Wine 11.23: MiniFreak V links,
  syncs and plays in REAPER and Ardour.
  1. Remove any yabridge installed from your distribution. yabridge finds `yabridge-host.exe`
     through `PATH` before `~/.local/share/yabridge`, and a 5.1.1 host doesn't work with nightly
     plugin files.
  2. From the newest successful
     [Automated builds](https://github.com/robbert-vdh/yabridge/actions/workflows/build.yml) run on
     `master`, download `yabridge-…tar.gz` and `yabridgectl-…tar.gz` (needs a GitHub login).
  3. Unpack both into `~/.local/share/yabridge`.
  4. Check with `yabridgectl status`.
- **[vstbridge](https://github.com/rations/vstbridge)**, a yabridge fork. MiniFreak V links and
  syncs in REAPER with vstbridge 0.0.5 built from source.

## Firmware updates

> **You flash firmware entirely at your own risk.** The author takes no responsibility whatsoever
> for a broken, unbootable or otherwise damaged device. If you can, update from Windows or macOS
> instead.

This has been tested once: a MiniFreak went from firmware 5.0 to 5.0.1 through MiniFreak V 5.1.1
standalone, and every block was written without errors. Flashing is still the riskiest thing you
can do through the bridge: if it fails halfway, the device may not start. Know your device's
recovery mode before you try (on the MiniFreak, hold **Shift + Oct −** while powering on).
Firmware updates haven't been tried at all with libusb older than 1.0.30.

What to expect:

1. MiniFreak V downloads the firmware from Arturia and restarts the synth into its updater, which
   shows up as *Arturia Firmware Updater*. MiniFreak V may not find it and stop with *update error*.
   Don't power off the synth; restart MiniFreak V instead, and it finds the updater.
2. Start the update again. Writing takes about **8 minutes**, with no visible progress for long
   stretches. Leave it alone.
3. The synth installs the firmware and restarts, which takes about a minute. MiniFreak V gives up
   before that and shows *device reboot timeout*. Don't power off the synth while it installs.
4. Restart MiniFreak V. It should report the firmware as up to date. If Link doesn't connect,
   restart both the synth and MiniFreak V once more.

The errors in steps 1 and 3 happen because MiniFreak V doesn't find the synth after it restarts.
Up to 0.3.0, the bridge passed the "device left" and "device arrived" events in a way the app
ignored. Since 0.3.1 MiniFreak V reacts to them, which may also help firmware updates, but no
update has been tried with 0.3.1 yet, so expect the errors above.

## Known issues

- **"Update required" after a synth restart.** Since 0.3.1, if you turn the synth off and on while
  MiniFreak V 5.1.1 is linked, MiniFreak V notices it leave and come back, closes the old connection
  and opens the new one. It then shows "Update required", although the synth answers exactly as it
  does at a normal start. This seems to happen inside MiniFreak V; Arturia also advises restarting
  MiniFreak V after the synth restarts. Restart MiniFreak V to link again.
- **yabridge 5.1.1 ignores mouse clicks.** See [yabridge and vstbridge](#yabridge-511-ignores-mouse-clicks).

## Troubleshooting

| Problem | Fix |
| --- | --- |
| `artwine-bridge: command not found` | `sudo ./install.sh` didn't finish. Run it again from the unpacked folder and read what it prints; it names the problem. (0.2.0 could stop without a message on systems with many libraries, such as Nobara; 0.2.1 fixes that.) |
| The app sees no hardware, and the log is empty or starts with a failing `init_context` | Check `wine --version`: Wine older than 11.2 can't load the bridge's Linux half (see [Requirements](#requirements)). In Bottles, check the bottle's runner |
| `open ... LIBUSB_ERROR_ACCESS` | The udev rule isn't active. Run `artwine-bridge devices`, then replug the device |
| The app crashes on start after an update | Run `artwine-bridge check` and open an issue with its output |
| "Unsupported sample rate" in MiniFreak V | Not a bridge problem; see [Multichannel audio interfaces](#multichannel-audio-interfaces) |

### Logging

Log every USB call an app makes:

```sh
ARTWINE_LOG=/tmp/artwine.log wine "C:\Program Files\Arturia\MiniFreak V\MiniFreak V.exe"
```

Log only while debugging. A linked MiniFreak makes about 1,000 USB calls a second, and logging them
slows the app noticeably: for example, the first on-screen key press after a preset change gets lost.

Add `ARTWINE_TRACE=1` to also log every other libusb call (with its first arguments and result),
what the app's hotplug callbacks return, and the first 64 bytes of each bulk transfer. The log grows
fast, so keep the test short.

### Multichannel audio interfaces

Wine can't open some multichannel layouts (for example 4.0 surround or 14-channel inputs), and
MiniFreak V then reports "Unsupported sample rate". Choose a stereo device, or create one in
PipeWire. MiniFreak V 5.1 also opens an input, so you may need a stereo device for both.

For example, a stereo input from inputs 1–2 of a 14-channel interface, saved as
`~/.config/pipewire/pipewire.conf.d/51-stereo-in.conf`:

```
context.modules = [
  { name = libpipewire-module-loopback
    args = {
      node.description = "Stereo In"
      capture.props = {
        node.name         = "stereo_in.capture"
        audio.position    = [ AUX0 AUX1 ]
        target.object     = "alsa_input.usb-..."   # from: pactl list short sources
        stream.dont-remix = true
        node.passive      = true
      }
      playback.props = {
        node.name      = "stereo_in"
        media.class    = "Audio/Source"
        audio.position = [ FL FR ]
      }
    }
  }
]
```

Restart PipeWire with `systemctl --user restart pipewire`, then choose "Stereo In" in the app, or
make it the default input with `pactl set-default-source stereo_in`.

For an output, swap the two sides: put `media.class = "Audio/Sink"` in `capture.props`, and
`target.object` plus the interface's channels (e.g. `[ FL FR ]`) in `playback.props`.

## Safety

- The bridge never detaches the kernel's audio or MIDI driver, so the device's normal MIDI port
  keeps working while the app uses its own interface.
- It skips re-selecting a USB configuration that's already active, because on Linux that would fail
  or reset the device.

## How it works

`libusb.dll` is a small Windows DLL built with MinGW. On first use it loads `artwine.so` from its own
folder through Wine's unix-library interface (`__wine_load_unix_lib`), then forwards each call as a
single argument block. Both halves run in the same 64-bit process, so device handles and descriptor
pointers pass through unchanged; only Windows' 32-bit `timeval` and `long` are converted.

Hotplug callbacks are queued on the Linux side. They run on the app's own thread the next time it
handles libusb events or finishes a synchronous transfer (libusb handles events during those too,
and MiniFreak V does most of its work with them). Like libusb, the bridge passes the callback the
device's real context, even when the app registered with the default (`NULL`) context; otherwise
MiniFreak V ignores the events.

### Older libusb

MiniFreak V uses two functions that are new in libusb 1.0.30: `libusb_get_device_string` and
`libusb_get_session_data`. `artwine.so` links to them weakly. With libusb 1.0.27 to 1.0.29 they're
missing, so the bridge does what libusb 1.0.30 does on Linux: it reads the device's `manufacturer`,
`product` or `serial` file in `/sys/bus/usb/devices/`, and builds the session value from the bus
number and device address.

How well this is tested:

- It gave the same results as libusb 1.0.30 on every device tested, including a MiniFreak.
- With the fallback forced, MiniFreak V 5.1.1 linked to a MiniFreak, and presets and knobs followed
  in both directions.
- It hasn't been tried with a synth on a system that actually has an older libusb.

For testing, `ARTWINE_FALLBACK=1` forces the fallback with any libusb, and `make test-fallback`
compares both methods on every attached USB device (read-only; nothing is opened).

## Disclaimer

Artwine Bridge is unofficial, unsupported software, provided as is, without warranty of any kind.
It's unlikely to damage your hardware or your computer, but it could: it talks directly to USB
devices and replaces files inside your Wine prefix. You install and use it at your own risk. The
author takes no responsibility whatsoever for any damage or loss it may cause, including devices
broken by a firmware update through the bridge.

Artwine Bridge isn't affiliated with, supported or endorsed by Arturia, the Wine project, libusb,
yabridge, vstbridge or any other third party, and the author doesn't endorse or represent any of
them. Arturia, MiniFreak, MiniFreak V, BeatStep Pro, REAPER and other product names are trademarks
of their owners, used here only to say what the software works with. The author claims no rights to
them or to any third party's copyrighted work.

Don't take problems to Arturia's support while the bridge is installed. Run
`artwine-bridge uninstall` first and check whether the problem is still there.

## Acknowledgements

- [libusb](https://libusb.info), which does the real USB work on the Linux side and which Arturia's
  apps already use.
- [Wine](https://www.winehq.org), whose unix-library interface makes the bridge possible.
- [yabridge](https://github.com/robbert-vdh/yabridge) by Robbert van der Helm and its fork
  [vstbridge](https://github.com/rations/vstbridge), which run Windows plugins in Linux DAWs.
- Arturia, for the MiniFreak and MiniFreak V. (Thanks only, not an affiliation.)

## License

Artwine Bridge's own code is LGPL-2.1-or-later (see `LICENSE`), like libusb and Wine.

- The repository holds no Arturia code, files or firmware. The bridge changes files only in your
  own Wine prefix, and keeps the originals.
- The `libusb.dll` it replaces is the stock open-source libusb (1.0.30) that Arturia ships under
  LGPL-2.1-or-later. That license explicitly lets users replace the library with a compatible one.
- The built `libusb.dll` includes Wine's `winecrt0` startup code (LGPL-2.1-or-later) and the
  MinGW-w64 runtime (permissive licenses). If you distribute built binaries, offer the source with
  them, as the LGPL requires.
