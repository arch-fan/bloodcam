<p align="center">
  <img src="assets/hicolor/256x256/apps/bloodcam.png" alt="" width="128" height="128">
</p>

<h1 align="center">Bloodcam</h1>

<p align="center">
  Takes the background out of your webcam and the noise out of your microphone, for all your calls on Linux.
</p>

<p align="center">
  <a href="https://github.com/arch-fan/bloodcam/actions/workflows/check.yml"><img src="https://github.com/arch-fan/bloodcam/actions/workflows/check.yml/badge.svg?branch=main" alt="State of the checks"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPLv3-a51d1d" alt="License: GPLv3"></a>
</p>

<p align="center">
  <img src="assets/window.webp" alt="The window: the picture that the others see, and under it a bar with the camera, the microphone, the background, the noise and the button that freezes. The options of the background are open over the picture" width="860">
</p>

It gives Meet, OBS and any other program a virtual camera and a virtual microphone. All the work is done on
your computer.

- **Camera.** Put a blur, a color or a picture of yours behind you. It runs on the GPU, through Vulkan, and
  can share the work with the NPU of an Intel processor.
- **Microphone.** Leave the noise around you out of the call. There are three levels, Light, Good and Best:
  each one sounds better and works more than the one before. It runs on the processor.
- **Off and frozen.** Turn the camera or the microphone off, each one alone, and the call goes on with a dark
  picture or with silence. Freeze the picture, also with the key F, and the others go on seeing the last one.
- **At rest.** When you close the window and no program uses the camera, the real one is turned off, with its
  light, and the GPU is left free. When nobody listens, the microphone is not read. Both come back by
  themselves, so there is no need to quit Bloodcam to save battery.

<p align="center">
  <img src="assets/before-after.webp" alt="A marble bust with a headset, in front of an untidy room and then in front of a studio" width="860">
</p>

## Install

It needs a desktop with Wayland, as those of GNOME and KDE are now.

### Fedora

For Fedora 44 and later, on a computer with an Intel or AMD processor:

1. Download the `.rpm` of the [last release](https://github.com/arch-fan/bloodcam/releases/latest) and open it, so that
   your desktop installs it.
2. Open **Bloodcam** from the menu. The microphone already works.
3. Press **Add the virtual camera** and write your password. It takes some minutes, and it is only done once.

If your computer has Secure Boot, the window then says how to accept the driver of the camera, with one restart.
[What the button does](docs/settings.md#the-virtual-camera-on-fedora).

### Nix

With [Nix](https://nixos.org/download/) and its flakes:

```sh
nix run github:arch-fan/bloodcam/stable           # try it
nix profile add github:arch-fan/bloodcam/stable   # install it, with its entry in the menu of the desktop
```

The first time takes some minutes, because Nix has to build it. The models come with it.

The microphone needs nothing more, but only root can make a virtual camera. On NixOS, a module makes it at each
boot. Add Bloodcam to the inputs of your flake:

```nix
inputs.bloodcam.url = "github:arch-fan/bloodcam/stable";
```

And then:

```nix
{ inputs, ... }: {
  imports = [ inputs.bloodcam.nixosModules.default ];
  programs.bloodcam.enable = true;
}
```

`stable` is always the last version. To get a new one, run `nix flake update bloodcam` in your flake, or
`nix profile upgrade bloodcam` if you installed it with the command above. `github:arch-fan/bloodcam`, without `/stable`,
is the newest code, before it is in a version.

### Other systems

Install [`v4l2loopback`](https://github.com/umlaeute/v4l2loopback). This command makes the camera until the next boot, and
with [two files](docs/settings.md#the-virtual-camera-on-other-systems) it is there at each one:

```sh
sudo modprobe v4l2loopback video_nr=60 card_label=Bloodcam exclusive_caps=1
```

## In a call

1. As the camera, choose **Bloodcam**.
2. As the microphone, leave the default one: it already sounds clean.

The second one needs WirePlumber 0.5 or later. With an older one, choose **Bloodcam** as the microphone too.

You can close the window: Bloodcam goes on in the tray. A click on its icon opens the window again, and in GNOME a
double click. Its menu turns the camera and the microphone on and off, freezes the picture, and turns the background
and the noise removal on and off. The eye of the icon is closed while the others do not see you live, and an amber point is
there while they do not hear you. If your desktop has no tray, Bloodcam goes on too: open it again from your
applications. GNOME needs an [extension](https://extensions.gnome.org/extension/615/appindicator-support/) to have one.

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

The photo with which `bloodcam bench` checks the camera models is of the astronaut Eileen Collins, by NASA, in
the public domain.
