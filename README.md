<p align="center">
  <a href="https://arch-fan.github.io/bloodcam/"><img src="assets/banner.webp" alt="Bloodcam: your room stays out of the call, and so does its noise. A marble bust with a headset, and the untidy room behind it that comes apart in red dots" width="100%"></a>
</p>

<p align="center">
  <a href="https://github.com/arch-fan/bloodcam/releases/latest"><img src="https://img.shields.io/github/v/release/arch-fan/bloodcam?style=flat-square&label=version&labelColor=0a0a0a&color=ef1635" alt="Last version"></a>
  <a href="https://github.com/arch-fan/bloodcam/actions/workflows/check.yml"><img src="https://img.shields.io/github/actions/workflow/status/arch-fan/bloodcam/check.yml?branch=main&style=flat-square&label=checks&labelColor=0a0a0a" alt="State of the checks"></a>
  <a href="#fedora"><img src="https://img.shields.io/badge/Fedora-rpm-ef1635?style=flat-square&labelColor=0a0a0a&logo=fedora&logoColor=white" alt="Fedora: rpm"></a>
  <a href="#nix-and-nixos"><img src="https://img.shields.io/badge/NixOS-flake-ef1635?style=flat-square&labelColor=0a0a0a&logo=nixos&logoColor=white" alt="NixOS: flake"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPLv3-ef1635?style=flat-square&labelColor=0a0a0a" alt="License: GPLv3"></a>
</p>

<p align="center">
  <b><a href="https://arch-fan.github.io/bloodcam/">Website</a></b> &nbsp;·&nbsp;
  <b><a href="#install">Install</a></b> &nbsp;·&nbsp;
  <a href="#in-a-call">In a call</a> &nbsp;·&nbsp;
  <a href="#settings">Settings</a> &nbsp;·&nbsp;
  <a href="docs/models.md">How it works</a> &nbsp;·&nbsp;
  <a href="CONTRIBUTING.md">Contributing</a>
</p>

Bloodcam gives Meet, OBS and any other program on Linux a virtual camera without your room, and a virtual microphone
without its noise. All the work is done on your computer: no account, and nothing of you is sent anywhere.

<p align="center">
  <img src="assets/demo.webp" alt="The window of Bloodcam. The pointer changes the background from Off to Blur, to Color and to Picture, takes the noise out of the voice, turns on Hear yourself, and freezes the picture" width="900">
</p>

<table align="center">
  <tr>
    <td align="center" width="25%"><b>10 ms</b><br>to clean a picture of 1080p, on the GPU of a laptop</td>
    <td align="center" width="25%"><b>8 %</b><br>of one core of the processor, to clean your voice</td>
    <td align="center" width="25%"><b>0 %</b><br>while nobody looks at you or listens to you</td>
    <td align="center" width="25%"><b>0 bytes</b><br>of your picture or your voice leave the computer</td>
  </tr>
</table>

<p align="center"><sub>On a Core Ultra 5 125U, with what comes chosen. <a href="docs/models.md">All the times</a>.</sub></p>

## What it does

**🎥 &nbsp;Your room is out of the picture.** Put a blur, a color or a picture of yours behind you. It runs on the GPU,
through Vulkan, and can share the work with the NPU of an Intel processor.

**🎙️ &nbsp;Your voice is alone.** Keyboards, fans and the people around you stay out of the call. There are three levels,
Light, Good and Best: each one sounds better and works more than the one before. While a call hears you the bar moves with
your voice: what is red stays, and what is grey is taken out. **Hear yourself**, in the panel of the microphone, lets you
hear both.

<p align="center">
  <img src="assets/voice.webp" alt="The wave of a voice in a pub, before and after Bloodcam: the noise between the words goes away, and the words stay" width="900">
</p>

**❄️ &nbsp;Off and frozen are real.** Turn the camera or the microphone off, each one alone, and the call goes on with a dark
picture or with silence. Press <kbd>F</kbd> to freeze, and the others go on seeing the last picture.

**🔋 &nbsp;At rest it costs nothing.** When no program uses the camera, the real one is turned off, with its light, and the GPU
is left free. When nobody listens, the microphone is not read. Both come back by themselves, so you never have to
quit it to save battery.

## Install

It needs a desktop with Wayland, as those of GNOME and KDE are now.

### Fedora

For Fedora 44 and later, on a computer with an Intel or AMD processor:

```sh
sudo dnf config-manager addrepo --from-repofile=https://arch-fan.github.io/bloodcam/rpm/bloodcam.repo
sudo dnf install bloodcam
```

Then open **Bloodcam** from the menu. The microphone already works. For the camera, press **Add the virtual camera** and
write your password: it takes some minutes, and it is only done once.

If your computer has Secure Boot, the window then says how to accept the driver of the camera, with one restart.
[What the button does](docs/settings.md#the-virtual-camera-on-fedora).

New versions come with the updates of your system. If you prefer not to use a terminal, download
[the rpm](https://github.com/arch-fan/bloodcam/releases/latest/download/bloodcam.x86_64.rpm) and open it.

### Nix and NixOS

With [Nix](https://nixos.org/download/) and its flakes:

```sh
nix run github:arch-fan/bloodcam/stable           # try it
nix profile add github:arch-fan/bloodcam/stable   # install it
```

The first time takes some minutes, because Nix has to build it. The models come with it.

The microphone needs nothing more, but only root can make a virtual camera. On NixOS a module makes it at each boot:

```nix
# flake.nix
inputs.bloodcam.url = "github:arch-fan/bloodcam/stable";

# The configuration of the computer
{ inputs, ... }: {
  imports = [ inputs.bloodcam.nixosModules.default ];
  programs.bloodcam.enable = true;
}
```

> [!TIP]
> `stable` is always the last version. To get a new one, run `nix flake update bloodcam` in your flake, or
> `nix profile upgrade bloodcam` if you installed it with the command above. Without `/stable` it is the newest code,
> before it is in a version.

### Other systems

For Ubuntu 24.04, Debian 13, Arch and others as new as those, on a computer with an Intel or AMD processor:

```sh
curl -fL https://github.com/arch-fan/bloodcam/releases/latest/download/bloodcam.x86_64.tar.gz | tar -xz -C ~/.local
```

It puts the program, its models, its icon and its entry in the menu in your user, without root. To get a new version, run
the same command again. [Where each thing goes, and how to remove it](docs/settings.md#the-archive).

The microphone needs nothing more. For the camera, install
[`v4l2loopback`](https://github.com/umlaeute/v4l2loopback). This command makes the camera until the next boot, and with
[two files](docs/settings.md#the-virtual-camera-on-other-systems) it is there at each one:

```sh
sudo modprobe v4l2loopback video_nr=60 card_label=Bloodcam exclusive_caps=1
```

## In a call

1. Choose **Bloodcam** as the camera.
2. Do not change the microphone. If the call uses the default one of your system, Bloodcam already takes the noise out of
   it before the others hear you.

With a WirePlumber older than 0.5 the second one does not happen by itself: choose **Bloodcam** as the microphone too.

You can close the window: Bloodcam goes on in the tray, and its menu turns each thing on and off. The icon says
how the others have you:

| <img src="assets/hicolor/48x48/apps/bloodcam.png" width="32" alt="The eye open"> | <img src="assets/hicolor/48x48/apps/bloodcam-off.png" width="32" alt="The eye closed"> | <img src="assets/hicolor/48x48/apps/bloodcam-mute.png" width="32" alt="The eye open, and an amber point"> | <img src="assets/hicolor/48x48/apps/bloodcam-off-mute.png" width="32" alt="The eye closed, and an amber point"> |
| :---: | :---: | :---: | :---: |
| They see and hear you | They do not see you live | They do not hear you | Neither of the two |

A click on it opens the window again, and in GNOME a double click. GNOME needs an
[extension](https://extensions.gnome.org/extension/615/appindicator-support/) to have a tray. Without one Bloodcam goes on
too: open it again from your applications.

To end it, choose **Quit** in that menu, or at the end of **Settings** in the window. Without Bloodcam your calls hear
the microphone as it is, also if you had turned it off.

## Settings

What you choose in the window is kept. If you prefer to write it, there is a
[file for it](docs/settings.md), and a module for Home Manager:

```nix
{ inputs, ... }: {
  imports = [ inputs.bloodcam.homeModules.default ];
  programs.bloodcam = {
    enable = true; # Installs it, and starts it in the tray with your desktop.
    images = [ ./office.jpg ./backgrounds ];
    settings = { background = "image"; noise = "light"; };
  };
}
```

## If something does not work

The program is new. It has been run on NixOS, on a laptop with an Intel GPU, and on Fedora in a virtual machine. AMD
GPUs, arm64 and other distributions are not tried yet: see [all the limits](docs/models.md#limits).

Open an [issue](https://github.com/arch-fan/bloodcam/issues) with what `bloodcam bench` prints. It says which
processor, kernel, GPU and drivers you have, and nothing else of you.

## More

- [Settings](docs/settings.md): the options, the files and the commands.
- [Models, engines and limits](docs/models.md): what runs, where, and how long it takes.
- [Contributing](CONTRIBUTING.md): how to change the program, and what each package does.

## License and credits

[GPL 3.0](LICENSE). It is written in [Blood](https://github.com/anomalyco/blood), and runs the models with
code of its own: no ONNX Runtime, no CUDA, no Python. The models are the work of others, and are not in this
repository:

| | By | License |
| --- | --- | --- |
| [Robust Video Matting](https://github.com/PeterL1n/RobustVideoMatting), for the background | Shanchuan Lin and others | GPL 3.0 |
| [DeepFilterNet3](https://github.com/Rikorose/DeepFilterNet), for the noise | Hendrik Schröter | MIT or Apache 2.0 |
| [DPDFNet](https://github.com/ceva-ip/DPDFNet), for the noise | Ceva | Apache 2.0 |

The letters of the window are [OpenMono](https://github.com/anomalyco/openmono), by Anomaly and others, and
[Anton](https://github.com/googlefonts/AntonFont), by its authors. A part of each is in
[`assets/fonts`](assets/fonts), under the SIL Open Font License 1.1.

The pictures of this page are of the program itself, with quality High and noise removal Best. The bust, its room and
the studio are 3D scenes made with models of [Poly Haven](https://polyhaven.com), which are in the public domain.

The photo with which `bloodcam bench` checks the camera models is of the astronaut Eileen Collins, by NASA, in
the public domain.
