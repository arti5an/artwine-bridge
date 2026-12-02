# Artwine Bridge

Artwine Bridge bridges music software for Windows running in Wine to USB hardware in Linux.

Arturia's software (MiniFreak V, Arturia Software Center, and others) doesn't support Linux. While you can run it under Wine, Wine doesn't support passing through USB connected hardware like the MiniFreak to the software.
This has meant that sync, preset transfer and firmware updates haven't worked. Playing over MIDI works, but **Link / Sync** is missing.

The software uses **libusb**, through a `libusb.dll`. On Windows that DLL relies
on WinUSB drivers, which Wine doesn't have, so under Wine the software never
finds the hardware.

Artwine Bridge replaces that `libusb.dll` with one that forwards each call to
the Linux libusb already on your system. The software synth and firmware on the hardware synth is unchanged, but the bridge lets them talk to each other.

> **Unofficial and unsupported.** Use it at your own risk. Artwine Bridge isn't affiliated with or
> endorsed by Arturia, Wine or anyone else. See [Disclaimer](#disclaimer).

```
MiniFreak V.exe ──► libusb.dll (Artwine, Windows side)
                        │  Wine unix call
                        ▼
                    artwine.so (Linux side) ──► libusb-1.0 ──► USB ──► MiniFreak
```

## Status

| App | Status |
| --- | --- |
| MiniFreak V 5.1.1 standalone ↔ MiniFreak firmware 5.0 | **Sync works** |
| Arturia Software Center 2.13 agent | Loads, sees devices |
| MiniFreak V VST3 in REAPER through [vstbridge](https://github.com/rations/vstbridge) 0.0.5 | **Sync works** |
| MiniFreak V VST3 in REAPER through a yabridge nightly build (5.1.1-72-g7529c2d6) | **Sync works**: the plugin window takes clicks, links and plays (see [yabridge and vstbridge](#yabridge-and-vstbridge)) |
| MiniFreak V VST3 in Ardour 9.10 through the same yabridge nightly | **Sync works**: links and plays. If MiniFreak V isn't listed, see [yabridge and vstbridge](#yabridge-and-vstbridge) |
| MiniFreak V VST3 through yabridge 5.1.1 (latest release) | The bridge works, but the plugin window ignores mouse clicks on Wine 9.22 and newer |
| MIDI Control Center (BeatStep Pro and other controllers) | **Not bridgeable**: libusb is built into the program, and it finds devices through Windows device APIs that Wine doesn't fill in |
| MiniFreak firmware update 5.0 → 5.0.1 from MiniFreak V 5.1.1 | **Works** once, with a false "device reboot timeout" error at the end (see [Firmware updates](#firmware-updates)) |
| Bottles 67.7 (Flatpak) with a Wine 11.2+ runner | **Probably works**: the bridge loads and sees USB devices with a kron4ek wine-11.22 staging runner. Tested in a VM only, not yet with an Arturia device. The default runner (soda 11.0) is too old; `artwine-bridge install` warns about it |
| Turning the synth off and on while MiniFreak V 5.1.1 is linked | **Partly**: since 0.3.1 MiniFreak V notices the synth leaving and coming back, closes the old connection and opens the new one. It then shows "Update required", although the synth answers exactly as at a normal start. This seems to happen inside MiniFreak V (Arturia also advises restarting MiniFreak V after the synth restarts). Restart MiniFreak V to link again |
| libusb older than 1.0.30 (Ubuntu 24.04, Fedora 44 without updates, Flatpak runtimes) | **Probably works**: the bridge uses its own fallback for the two libusb 1.0.30 functions MiniFreak V needs. It gave the same results as libusb 1.0.30 on every device tested, including a MiniFreak. With the fallback forced (`ARTWINE_FALLBACK=1`), MiniFreak V 5.1.1 linked to a MiniFreak and presets and knobs followed both ways. Not yet tried with a synth on a system that really has an older libusb |

## Requirements

- **Wine 11.2 or newer**, 64-bit prefix. Older Wine loads the bridge, but the app sees no hardware.
  `wine --version` shows yours; `artwine-bridge install` warns if it's too old.
  - Works: Arch's `wine` and `wine-staging`, Nobara 44 (comes with wine-staging 11.17), and WineHQ's
    **development** or **staging** packages (`winehq-devel`, `winehq-staging`) on Fedora, Ubuntu and Debian.
    Tested with 11.2 to 11.23.
  - Too old: WineHQ **stable** (11.0), the Wine that comes with Ubuntu 24.04 (9.0), and Bottles' default
    runner (soda 11.0). Wine 12.0, the next stable release, should work but isn't out yet.
  - Bottles: choose a runner with Wine 11.2 or newer in the bottle's settings, for example a kron4ek
    wine-11.x staging runner.
- The Arturia app already installed in that Wine prefix, for example MiniFreak V through Arturia Software Center
- libusb 1.0.27 or newer. The package is `libusb` on Arch, `libusb1` on Fedora/Nobara (not `libusb`,
  which is the old 0.1 library) and `libusb-1.0-0` on Debian/Ubuntu. Check with `pacman -Q libusb`,
  `rpm -q libusb1` or `dpkg -s libusb-1.0-0`. With 1.0.30 or newer the bridge uses libusb's own
  functions; with 1.0.27 to 1.0.29 it uses its fallback (see Status)

## Install

Type the commands below in a terminal (Konsole on KDE, Console or Terminal on GNOME). Text after
`#` is a comment; you don't need to type it.

1. **Download.** If `~/Downloads` has an earlier Artwine Bridge download, remove it first, so the
   commands below only find the new one: `rm -rf ~/Downloads/artwine-bridge-*`. Then download
   `artwine-bridge-<version>-x86_64.tar.gz` from the
   [latest release](https://github.com/ostropunk/artwine-bridge/releases/latest). Your browser saves
   it in `~/Downloads`. Unpack it there and go into the new folder:

   ```sh
   cd ~/Downloads
   tar xzf artwine-bridge-*-x86_64.tar.gz
   cd artwine-bridge-*/
   ```

2. **Install** it. No compiler is needed:

   ```sh
   sudo ./install.sh
   ```

   `sudo` asks for your password, and nothing shows while you type it; that's normal. It installs
   to `/usr/local` and a udev rule (which lets your user open the device) to `/etc/udev/rules.d`.
   It should end with **"Artwine Bridge installed in /usr/local"**. If it stops before that, it
   says why, usually that libusb is missing or older than 1.0.27 (see [Requirements](#requirements)).
   Fix that and run it again.

3. **Connect the synth** with a USB cable and turn it on. If it was already connected, unplug it
   and plug it back in, so the new udev rule applies. Then check that you can reach it:

   ```sh
   artwine-bridge devices
   ```

   - `ok         1c75:0602 MiniFreak`: ready.
   - `no access`: unplug and replug the device, then try again.
   - `no Arturia USB device found`: check the cable and that the device is on.

4. **Bridge your Arturia apps:**

   ```sh
   artwine-bridge install
   ```

   This bridges every Arturia app in `~/.wine`, Wine's default prefix. If you installed the
   Arturia app in another prefix (your own `WINEPREFIX`, or a Lutris prefix), add
   `--prefix /path/to/that/prefix`. Each line should say `bridged`.

5. **Restart the Arturia app**: close it if it's running, then start it from your app menu or
   with, for example:

   ```sh
   wine "C:\Program Files\Arturia\MiniFreak V\MiniFreak V.exe"
   ```

To remove it again: `artwine-bridge uninstall` (puts the original DLLs back), then
`sudo ./install.sh --uninstall` from the unpacked folder.

### Build it yourself

Needs `mingw-w64-gcc`, `gcc`, `make`, `pkg-config`, libusb headers, and Wine's
`x86_64-windows` import libraries (`libwinecrt0.a`, `libntdll.a`):

- Arch: `sudo pacman -S --needed mingw-w64-gcc base-devel libusb wine`
- Fedora/Nobara with Fedora's own Wine: `sudo dnf install mingw64-gcc gcc make pkgconf libusb1-devel wine-devel`
- Fedora/Nobara with WineHQ's Wine (`/opt/wine-staging` etc.): the same without `wine-devel`. WineHQ's
  package already includes the libraries, and Fedora's `wine-devel` conflicts with it
- The `.a` files in `x86_64-unix` have the same names but are the wrong kind; don't copy them
- `make` finds the Wine libraries itself; if it can't, run `make WINELIB=/path/to/wine/x86_64-windows`

```sh
make
sudo make install            # or build the PKGBUILD in packaging/arch
sudo udevadm control --reload
```

Then continue with step 3 of [Install](#install): connect the synth, `artwine-bridge devices`,
`artwine-bridge install`, and restart the Arturia app.

## Usage

```
artwine-bridge [--prefix DIR] [--no-auto] status | install | uninstall | check | auto [on|off] | devices
```

- `status` lists every libusb DLL in the prefix: `original`, `bridged`, `outdated` or `broken`.
- `install` bridges them. The originals are kept next to them as `libusb.dll.orig`, and running it again is safe.
  On systems with systemd it also turns on `auto` (see below), unless you pass `--no-auto` or have run `auto off`.
- `uninstall` puts the originals back.
- `check` lists libusb functions an app uses that the bridge doesn't export yet.
  Run it after app updates: an app that gets a missing function may crash instead of reporting an error.
- `auto` watches the bridged DLLs with a systemd user path unit and re-runs `install` when an app
  update replaces one. Arturia's installers do this on every update. It's on by default.
  `auto off` turns it off and is remembered, so later installs leave it off; `auto on` turns it back on,
  and `auto` alone shows the current setting. `uninstall` removes the units.
- `devices` shows Arturia USB devices and whether your user can open them.

The default prefix is `$WINEPREFIX`, or `~/.wine` if that isn't set.

## Firmware updates

Tested once: a MiniFreak went from firmware 5.0 to 5.0.1 through MiniFreak V 5.1.1 standalone.
Every block was written without errors. It's still a single test. Flashing firmware is the riskiest
thing you can do through the bridge: if it fails halfway, the device may not start. Know your
device's recovery mode before you try. On the MiniFreak, hold **Shift + Oct −** while powering on.
With libusb older than 1.0.30 (the bridge's fallback, see [How it works](#how-it-works)), firmware
updates haven't been tried at all.

> **You flash firmware entirely at your own risk.** The author takes no responsibility whatsoever
> for a broken, unbootable or otherwise damaged device. If you can, update from Windows or macOS
> instead.

What to expect:

1. MiniFreak V downloads the firmware from Arturia, then restarts the synth into its updater (it
   shows up as *Arturia Firmware Updater*). MiniFreak V may not find it and stops with *update
   error*. Don't power off the synth. Restart MiniFreak V (software), and it finds the updater.
2. Start the update again. Writing takes about **8 minutes**, with no visible progress for long
   stretches. Leave it alone.
3. The synth then installs the firmware and restarts, which takes about a minute. MiniFreak V gives
   up before that and shows *device reboot timeout*. Don't power off the synth while it installs.
4. Restart MiniFreak V (software). It should report the firmware as up to date. If Link doesn't connect,
   restart both the synth and MiniFreak V (software) once more.

The errors in steps 1 and 3 came from MiniFreak V not finding the synth after it restarts: up to
0.3.0 the bridge passed the "device left" and "arrived" events to the app in a way it ignored.
Since 0.3.1 MiniFreak V reacts to them (see Status), which may also help firmware updates, but no
update has been tried with 0.3.1 yet, so expect the errors above.

## yabridge and vstbridge

[yabridge](https://github.com/robbert-vdh/yabridge) runs Windows VST plugins in
Linux DAWs. The MiniFreak V plugin loads the same
`C:\ProgramData\Arturia\Shared\x64\libusb.dll` as the standalone app, so
bridging the prefix yabridge uses should be enough. Run
`artwine-bridge --prefix <yabridge prefix> install`.

Only one process can hold the synth's sync interface at a time. Close the
standalone app before you open the plugin, as you would on Windows.

Turn the synth on before you start the DAW or add MiniFreak V. In one test, a synth turned on
after the plugin had loaded didn't link until REAPER was restarted.

Known issue: with yabridge 5.1.1, the latest release, on Wine 9.22 or newer, plugin windows draw
but don't respond to the mouse ([yabridge#432](https://github.com/robbert-vdh/yabridge/issues/432)).
This isn't caused by Artwine Bridge, and yabridge's development version fixes it. Two ways around it:

- **A yabridge nightly build.** Download `yabridge-…tar.gz` and `yabridgectl-…tar.gz` from the
  newest successful [Automated builds](https://github.com/robbert-vdh/yabridge/actions/workflows/build.yml)
  run on `master` (downloads need a GitHub login), unpack them to `~/.local/share/yabridge`
  (`yabridgectl` goes in the same folder), and remove a yabridge installed from your
  distribution first: yabridge finds `yabridge-host.exe` through `PATH` before
  `~/.local/share/yabridge`, and a 5.1.1 host doesn't work with nightly plugin files. Check with
  `yabridgectl status`. Tested with 5.1.1-72-g7529c2d6 on Wine 11.23: MiniFreak V links, syncs
  and plays in REAPER.
- **[vstbridge](https://github.com/rations/vstbridge)**, a yabridge fork. MiniFreak V links and
  syncs from inside REAPER with vstbridge 0.0.5 built from source.

Ardour 9.10 didn't scan for VST3 plugins by itself on a fresh setup. If MiniFreak V isn't in its
plugin list, open **Window → Plugin Manager**, click **Re-scan All**, and restart Ardour if it
still doesn't appear.

REAPER lists each VST3 filename once, so don't keep yabridge's and vstbridge's copies of the same
plugin in `~/.vst3` at the same time.

## Troubleshooting

Log every USB call an app makes:

```sh
ARTWINE_LOG=/tmp/artwine.log wine "C:\Program Files\Arturia\MiniFreak V\MiniFreak V.exe"
```

Only log while debugging. A linked MiniFreak makes about 1,000 USB calls a second, and logging each
one slows the app enough to notice: for example, the first on-screen key press after a preset change
gets lost.

Add `ARTWINE_TRACE=1` to also log every other libusb call the app makes (with its first arguments
and result), what its hotplug callbacks return, and the first 64 bytes of each bulk transfer. The
log grows fast; use it for a short test only.

- `artwine-bridge: command not found`: `sudo ./install.sh` didn't finish. Run it again from the
  unpacked folder and read what it prints; it names the problem. Version 0.2.0 could stop without
  a message on systems with many libraries (such as Nobara); 0.2.1 fixes that.
- The app sees no hardware, and the log (if any) is empty or starts with `init_context` failing:
  check `wine --version`. Wine older than 11.2 can't load the bridge's Linux half (see
  [Requirements](#requirements)). In Bottles, check the bottle's runner.
- `open ... LIBUSB_ERROR_ACCESS`: the udev rule isn't active. Run `artwine-bridge devices`, then replug.
- App crashes on start after an update: run `artwine-bridge check` and open an issue with its output.
- "Unsupported sample rate" in MiniFreak V: this isn't a bridge problem. Wine can't
  open multichannel interfaces in some layouts (for example 4.0 surround, or
  14-channel inputs). Choose a stereo device, or create one in PipeWire.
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

  Restart PipeWire (`systemctl --user restart pipewire`), then choose "Stereo In" in the app, or make
  it the default input with `pactl set-default-source stereo_in`. For output, swap the two
  sides: `media.class = "Audio/Sink"` on capture, and `target.object` plus the
  interface's channels (e.g. `[ FL FR ]`) on playback. MiniFreak V 5.1 also opens an input,
  so both may need a stereo device.

## Safety

- The bridge never detaches the kernel's audio or MIDI driver, so the device's
  normal MIDI port keeps working while the app uses its own interface.
- Re-selecting the USB configuration that's already active is skipped, because
  on Linux that would fail or reset the device.

## How it works

`libusb.dll` is a small Windows DLL built with MinGW. On first use it loads
`artwine.so` from its own folder through Wine's unix-library interface
(`__wine_load_unix_lib`), then forwards each call with one argument block.
Both halves run in the same 64-bit process, so device handles and descriptor
pointers pass through unchanged. Only Windows' 32-bit `timeval` and `long` are
converted. Hotplug callbacks are queued on the Linux side and run on the
app's own thread the next time it handles libusb events or finishes a synchronous transfer (libusb
handles events inside those too, and MiniFreak V does most of its work with them). Like libusb, the
bridge passes the callback the device's real context, even when the app registered with the default
(`NULL`) context; MiniFreak V ignores the events otherwise.

MiniFreak V uses two functions that are new in libusb 1.0.30: `libusb_get_device_string` and
`libusb_get_session_data`. `artwine.so` links to them weakly. With an older libusb (1.0.27 to 1.0.29)
they're missing, and the bridge does what libusb 1.0.30 does on Linux instead: it reads the device's
`manufacturer`, `product` or `serial` file in `/sys/bus/usb/devices/`, and builds the session value
from the bus number and device address. `ARTWINE_FALLBACK=1` forces the fallback with any libusb,
for testing; `make test-fallback` compares both on every attached USB device (read-only, nothing is
opened).

## Disclaimer

Artwine Bridge is unofficial, unsupported software, provided as is, without warranty of any kind.
It's unlikely to damage your hardware or your computer, but it could harm either or both: it talks
directly to USB devices and replaces files inside your Wine prefix. You install and use it at your
own risk. The author takes no responsibility whatsoever for any damage or loss it may cause,
including devices broken by a firmware update through the bridge.

Artwine Bridge isn't affiliated with, supported or endorsed by Arturia, the Wine project, libusb,
yabridge, vstbridge or any other third party, and the author doesn't endorse or represent any of
them. Arturia, MiniFreak, MiniFreak V, BeatStep Pro, REAPER and other product names are trademarks
of their owners, used here only to say what the software works with. The author claims no rights to
them or to any third party's copyrighted work.

Don't take problems to Arturia's support while the bridge is installed. Run
`artwine-bridge uninstall` first and check whether the problem is still there.

## Acknowledgements

- [libusb](https://libusb.info), which does the real USB work on the Linux side and which Arturia's apps already use.
- [Wine](https://www.winehq.org), whose unix-library interface makes the bridge possible.
- [yabridge](https://github.com/robbert-vdh/yabridge) by Robbert van der Helm and its fork
  [vstbridge](https://github.com/rations/vstbridge), which run Windows plugins in Linux DAWs.
- Arturia, for the MiniFreak and MiniFreak V. (Thanks only, not an affiliation.)

## License

Artwine Bridge's own code is LGPL-2.1-or-later (see `LICENSE`), like libusb and Wine.

- The repository holds no Arturia code, files or firmware. The bridge changes files in your own Wine
  prefix only, and keeps the originals.
- The `libusb.dll` it replaces is the stock open-source libusb (1.0.30) that Arturia ships under
  LGPL-2.1-or-later. That license explicitly lets users replace the library with a compatible one.
- The built `libusb.dll` includes Wine's `winecrt0` startup code (LGPL-2.1-or-later) and the
  MinGW-w64 runtime (permissive licenses). If you distribute built binaries, offer the source with
  them, as the LGPL requires.
