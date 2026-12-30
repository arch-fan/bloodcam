# Settings

What you choose in the window is kept, so most people need nothing of this page.

| File | |
| --- | --- |
| `~/.config/bloodcam/config.toml` | Your settings, or those of Home Manager. The program only reads it |
| `~/.local/state/bloodcam/state.toml` | What you chose in the window or in the tray |

The options of the command line win over the window, and the window wins over `config.toml`. So a setting
that you have also changed in the window does nothing until you delete `state.toml`, or its line there.

## Options

They have the same names in `config.toml` and on the command line: `noise = "good"` is `--noise good`.

| Option | Default | |
| --- | --- | --- |
| `camera` | the first one | A path, or a part of its name |
| `camera_off` | `false` | `true` leaves the camera off: the other programs get a dark picture |
| `mode` | the largest one up to 1080p that is fluid | Size and rate: `"1280x720"`, `"1920x1080@30"` |
| `background` | `"blur"` | `"off"`, `"blur"`, `"color"` or `"image"`. `off` gives the camera as it is |
| `blur` | `50` | How strong it is, from 1 to 100 |
| `color` | `"#78ff9b"` | The color for `"color"` |
| `image` | the first one that there is | The picture for `"image"` |
| `images` | | A list of pictures, or of folders of them, for the window. Only in `config.toml` |
| `microphone` | that of the desktop | A part of its name |
| `microphone_off` | `false` | `true` leaves the microphone off: the other programs get silence |
| `noise` | `"light"` | `"off"`, `"light"`, `"good"` or `"best"`. `off` gives the microphone as it is |
| `limit` | `30` | How many decibels the noise goes down. `100` leaves nothing of it |
| `output` | the one called Bloodcam, or the first free one | The virtual camera, as `"/dev/video60"` |
| `model`, `engine`, `framing`, `view` | | See [Models, engines and limits](models.md) |

```toml
background = "image"
images = ["~/Pictures/office.jpg", "/etc/backgrounds"]
noise = "good"
```

## Off, frozen and at rest

| | The other programs get | The real one |
| --- | --- | --- |
| Camera off | A dark picture | Closed, with its light |
| Picture frozen | The last picture | On for one minute more, and then closed |
| Microphone off | Silence, if they use the default microphone | Closed |
| Noise removal `off` | The microphone as it is | In use |

**Hear yourself** uses the microphone too, also when no other program does. It ends when the window is closed.

What is off stays off the next time that the program starts, so a camera never turns on by surprise. A frozen
picture is never kept: the program starts without it, and turning the camera off ends it too.

If the program is killed, or your session ends, while the picture is frozen, the camera is off the next time. When
`state.toml` cannot be read, the camera and the microphone start off, the window says so, and the old file is
`state.toml.broken`.

When nobody uses the camera, or its window is closed, minimized or in another workspace, it is closed after ten
seconds. Then Bloodcam only waits: it wakes up less than once a second, does not use the GPU, and lets the
sound card sleep. There is no need to quit it to save battery.

## Home Manager

The [example of the README](../README.md#settings) installs the program and writes `config.toml` from
`settings` and `images`. There are two more options:

- `autostart = false`: it does not start with your desktop.
- `package = null`: it only writes `config.toml`, and installs nothing.

## Commands

| Command | |
| --- | --- |
| `bloodcam` | Opens the window, also when Bloodcam is already running. Another version takes its place, and a call goes on with it |
| `bloodcam --no-window` | Starts in the tray, without showing the window |
| `bloodcam devices` | Lists the cameras with their modes, the virtual cameras, the microphones, the engines and the models |
| `bloodcam bench` | Says whether the models give the right result on your computer, and how long they take |

## Pictures

In **Background**, **Picture** and **+ Add** open the file chooser of your desktop. What you add is copied to
`~/.local/share/bloodcam/images`, so it stays when you move or delete the original. In file systems that
can share blocks, such as btrfs and XFS, the copy takes no space. **Remove picture** deletes that copy, and
never the original. The pictures of `images` are used from where they are, and cannot be removed there.

PNG, JPEG, WebP, GIF and BMP can be read, up to 67 megapixels.

## Folders

The program follows the [XDG Base Directory](https://specifications.freedesktop.org/basedir-spec/latest/) standard, so
these are other ones if you have set `XDG_CONFIG_HOME`, `XDG_STATE_HOME`, `XDG_DATA_HOME` or `XDG_CACHE_HOME`:

| Folder | |
| --- | --- |
| `~/.config/bloodcam` | The settings |
| `~/.local/state/bloodcam` | What you chose in the window |
| `~/.local/share/bloodcam` | The pictures that you add, and the models that you download |
| `~/.cache/bloodcam` | How fast each engine is. It is made again if you delete it |

In the package of Fedora, **Start with your session**, in **Settings**, writes `~/.config/autostart/bloodcam.desktop`.

## The archive

The archive for the systems without a package puts all in `~/.local`:

| Where | What |
|---|---|
| `bin/bloodcam` | The program |
| `share/bloodcam` | The models and the letters. The pictures that you add go there too |
| `share/applications`, `share/icons` | The entry in the menu, and its icons |
| `share/licenses/bloodcam` | The licenses |

It needs what a desktop with GNOME or KDE already has, and the Vulkan driver of your GPU: `mesa-vulkan-drivers` on Debian
and Ubuntu, and `vulkan-intel`, `vulkan-radeon` or `nvidia-utils` on Arch.

This takes it all away, with the pictures that you have added:

```sh
rm -r ~/.local/bin/bloodcam ~/.local/share/{bloodcam,licenses/bloodcam,applications/bloodcam.desktop}
rm ~/.local/share/icons/hicolor/*/apps/bloodcam*.png
```

To check that it is the one that was published, with GnuPG:

```sh
url=https://github.com/arch-fan/bloodcam/releases/latest/download/bloodcam.x86_64.tar.gz
curl -fLO $url -O $url.asc
curl -f https://arch-fan.github.io/bloodcam/rpm/arch-fan-classic.asc | gpg --import
gpg --verify bloodcam.x86_64.tar.gz.asc
```

The key is `D076 3E2A 3236 339E 2221  4BEC 74BE EC21 42A0 691E`.

## The new versions on Fedora

They come from a repository of Bloodcam, `/etc/yum.repos.d/bloodcam.repo`. The rpm has it too, so it is there also when
you install only that file. The first time, `dnf` asks if you accept the key that signs them:

`87C0 AB7D B3C5 18BB 36F6 D81F 4D88 5C73 5848 9F09 0EFB 8D8E 7906 9708 560F 41B4`

It is ML-DSA-87 with Ed448, so a quantum computer does not break it either.

## The virtual camera on Fedora

A virtual camera needs the driver `v4l2loopback`, which Fedora does not have. The button **Add the virtual camera** runs
[a program](../packaging/fedora/add-camera) as root, that does this:

1. It adds the repository of [RPM Fusion](https://rpmfusion.org), only for the two packages of that driver.
2. It installs them, with what Fedora needs to build a driver: about 160 MB to download, and 500 MB on the disk.
3. It builds the driver. Fedora builds it again by itself for each new version of Linux.
4. It turns on `bloodcam-camera.service`, which adds the camera in each start of the computer.

With Secure Boot, it also asks the computer to accept the key with which that driver is signed. It does so in the next
start, on a blue screen, if you say yes there. The steps are in **Camera**.

What it says is in the journal: `journalctl -t bloodcam-camera`.

When you remove Bloodcam, the repository goes away with it, and the camera too, at the latest when the computer starts
again. The driver stays, because other programs can use it. This takes it away, with what built it:

```sh
sudo dnf remove v4l2loopback akmods kernel-devel kernel-devel-matched
```

It does not work on Silverblue and the other editions of Fedora whose system cannot be changed.

## The virtual camera on other systems

On NixOS the module of the README adds it in each start. On systems that are not Fedora either, write these two files:

```sh
# /etc/modules-load.d/v4l2loopback.conf
v4l2loopback
```

```sh
# /etc/modprobe.d/v4l2loopback.conf
options v4l2loopback video_nr=60 card_label=Bloodcam exclusive_caps=1
```

If another program already uses `v4l2loopback`, the module is loaded and does not read its options again.
Then add one more camera to it:

```sh
sudo v4l2loopback-ctl add -n Bloodcam -x 1 60
```

## The models

The package of Nix has them all, and the others all but High, which is large. When you choose one that is not there,
the window downloads it from its author to `~/.local/share/bloodcam`, and checks that it is the right one. It uses
`curl`.

They are looked for in the folder that `BLOODCAM_MODELS` says, in that one, and in `bloodcam` of each folder of
`XDG_DATA_DIRS`. You can also put them there by yourself:

| File | From |
| --- | --- |
| `rvm_mobilenetv3_fp32.onnx`, `rvm_resnet50_fp32.onnx` | [Robust Video Matting](https://github.com/PeterL1n/RobustVideoMatting/releases/tag/v1.0.0) |
| `voice/deepfilternet3/enc.onnx`, `erb_dec.onnx`, `df_dec.onnx` | `DeepFilterNet3_onnx.tar.gz` of [DeepFilterNet](https://github.com/Rikorose/DeepFilterNet/tree/main/models) |
| `voice/dpdfnet2_48khz_hr.onnx`, `voice/dpdfnet8_48khz_hr.onnx` | [DPDFNet](https://huggingface.co/Ceva-IP/DPDFNet/tree/main/onnx) |

Any other `.onnx` of RVM in that folder is also in the list of the window.

## The letters and the icon

The window has its own. The program looks for them from the folder where it is: `../share/bloodcam/fonts`, for
what is in `assets/fonts`, and `../share/icons/hicolor`, for what is in `assets/hicolor`. The packages put them
there. Without them, the window has the letters of your desktop and no icon.
