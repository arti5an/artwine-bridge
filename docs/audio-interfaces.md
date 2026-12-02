# Multichannel audio interfaces

Back to the [README](../README.md).

This isn't a bridge problem, but it's common with MiniFreak V in Wine. Wine can't open some
multichannel layouts (for example 4.0 surround or 14-channel inputs), and MiniFreak V then reports
**"Unsupported sample rate"**. Choose a stereo device, or create one in PipeWire. MiniFreak V 5.1
also opens an input, so you may need a stereo device for both.

## A stereo input

This takes inputs 1–2 of a 14-channel interface. Save it as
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

## A stereo output

Swap the two sides: put `media.class = "Audio/Sink"` in `capture.props`, and `target.object` plus
the interface's channels (e.g. `[ FL FR ]`) in `playback.props`.
