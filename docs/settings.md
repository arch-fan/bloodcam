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
| `limit` | `24` | How many decibels the noise goes down. `100` leaves nothing of it |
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

What is off stays off the next time that the program starts, so a camera never turns on by surprise. A frozen
picture is never kept: the program starts without it, and turning the camera off ends it too.

If the program is killed, or your session ends, while the picture is frozen, the camera is off the next time. When
`state.toml` cannot be read, the camera and the microphone start off, the window says so, and the old file is
`state.toml.broken`.

When nobody uses the camera, or its window is closed, minimized or in another workspace, it is closed after ten
seconds. With X11 the program cannot know that its window is minimized, so there you have to close it. Then
Bloodcam only waits: it wakes up less than once a second, does not use the GPU, and lets the sound card
sleep. There is no need to quit it to save battery.

## Home Manager

The [example of the README](../README.md#settings) installs the program and writes `config.toml` from
`settings` and `images`. There are two more options:

- `autostart = false`: it does not start with your desktop.
- `package = null`: it only writes `config.toml`, and installs nothing.

## Commands

| Command | |
| --- | --- |
| `bloodcam` | Opens the window, also when Bloodcam is already running |
| `bloodcam --no-window` | Starts in the tray, without showing the window |
| `bloodcam devices` | Lists the cameras with their modes, the virtual cameras, the microphones, the engines and the models |
| `bloodcam bench` | Says whether the models give the right result on your computer, and how long they take |

## Pictures

In the window, **Picture** and **+ Add** open the file chooser of your desktop. What you add is copied to
`~/.local/share/bloodcam/images`, so it stays when you move or delete the original. In file systems that
can share blocks, such as btrfs and XFS, the copy takes no space. **Remove picture** deletes that copy, and
never the original. The pictures of `images` are used from where they are, and cannot be removed there.

PNG, JPEG, WebP, GIF and BMP can be read, up to 67 megapixels.

## The virtual camera at each boot

On NixOS the module of the README does it. On other systems, write these two files:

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

Nix downloads them. If you build the program without Nix, put them in `~/.local/share/bloodcam`, with the
names that their authors gave them:

| File | From |
| --- | --- |
| `rvm_mobilenetv3_fp32.onnx`, `rvm_resnet50_fp32.onnx` | [Robust Video Matting](https://github.com/PeterL1n/RobustVideoMatting/releases/tag/v1.0.0) |
| `voice/deepfilternet3/enc.onnx`, `erb_dec.onnx`, `df_dec.onnx` | `DeepFilterNet3_onnx.tar.gz` of [DeepFilterNet](https://github.com/Rikorose/DeepFilterNet/tree/main/models) |
| `voice/dpdfnet2_48khz_hr.onnx`, `voice/dpdfnet8_48khz_hr.onnx` | [DPDFNet](https://huggingface.co/Ceva-IP/DPDFNet/tree/main/onnx) |

You only need those that you use. Any other `.onnx` of RVM in that folder is also in the list of the window.

## The letters and the icon

The window has its own. The program looks for them from the folder where it is: `../share/bloodcam/fonts`, for
what is in `assets/fonts`, and `../share/icons/hicolor`, for what is in `assets/hicolor`. Nix puts them there.
Without them, the window has the letters of your desktop and no icon.
