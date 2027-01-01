# Models, engines and limits

What comes chosen is right for most people. This page is for those who want to know what it is.

## The microphone

Each level of **Noise removal** is a network. They work at 48 kHz, on one core of the processor, with code
of this project that uses AVX2 or NEON. They count with 16 bits, and with AVX2 Best does it with 8, and so does the
part of Good that remembers the voice. Good and Best take less where the processor has AVX-VNNI, or the VNNI of AVX-512.

| Level | Network | Delay | 10 ms of sound take | With ONNX Runtime |
| --- | --- | --- | --- | --- |
| Light | DeepFilterNet3 | 30 ms | 0.27 / 0.33 to 0.58 ms | 0.68 / 1.34 ms |
| Good | DPDFNet2 | 50 ms | 0.53 / 0.97 ms | 1.74 / 3.83 ms |
| Best | DPDFNet8 | 50 ms | 0.95 / 1.84 ms | 4.39 / 9.58 ms |

The two times are those of a performance core and of an efficiency core of a Core Ultra 5 125U, which has
AVX-VNNI, with one hop each 10 ms as in a call. On an efficiency core Light takes about 0.33 ms in some runs and 0.57 in
others, and what decides it is not known. The whole program, with Light and the camera off, takes about 8 % of a core.

PipeWire adds some delay of its own: **Noise** in the window says how much it is in all.

The noise goes down 30 decibels, to 3 % of what it was, and not to nothing, because a little of it sounds
more natural than silence. That is `limit`.

## The camera

**Quality** is the model, one of the two that [RVM](https://github.com/PeterL1n/RobustVideoMatting)
publishes. Normal is `mobilenetv3`, which RVM recommends for most uses. High is `resnet50`, a little more
exact and much larger.

**Runs on** is the engine: a GPU, or an NPU of Intel together with the GPU of the same processor. With only
one engine there is nothing to choose, and the window does not ask.

| `engine` | |
| --- | --- |
| `"save"` | The one that spends the least, among those that are fast enough for the camera. The default |
| `"fast"` | The one that takes the least time |
| an id, or a part of a name | That one, from the list of `bloodcam devices` |

To choose, the program measures each engine for a moment, and measures again when the GPU, its driver or
the version of Bloodcam changes. The times are in `~/.cache/bloodcam/speeds.json`: delete it to measure
everything again. If the engine that you chose is not there or fails, another one takes its place, and
the window says so. The processor can also do the work of a GPU, but it is slow, so it is only used when
there is nothing else.

On a laptop with a Core Ultra 5 125U limited to 22 W, with a simulated camera of 1080p that gives 30 pictures a second in
NV12, blur, and the window open:

| | Each picture | GPU busy | NPU busy | Chip, without its cores |
| --- | --- | --- | --- | --- |
| Normal, on the GPU | 10 ms | 26 % | | 6.4 W |
| Normal, on the NPU and the GPU | 22 ms | 13 % | 39 % | 7.0 W |
| High, on the GPU | 35 ms, so 28 a second | 90 % | | 13.4 W |
| High, on the NPU and the GPU | 32 ms | 12 % | 74 % | 9.8 W |

The time of a picture goes from when the program takes it from the camera until it gives the result to the virtual one.
It does not count what the camera needs to make it. With a camera that gives MJPEG it is about 2 ms more, to read the
JPEG.

So there the NPU saves energy with the large model, and not with the small one.

### Modes, and where they come from

**How much of you is seen** is `framing`. RVM finds the person in a small copy of the picture, and then
refines the edges in the large one. The sizes of the copy are those of RVM:

| `framing` | Long side of the copy | From |
| --- | --- | --- |
| `"auto"` | 512 | `auto_downsample_ratio` in [`inference.py`](https://github.com/PeterL1n/RobustVideoMatting/blob/master/inference.py) |
| `"portrait"` | 480 | The table in [`inference.md`](https://github.com/PeterL1n/RobustVideoMatting/blob/master/documentation/inference.md) |
| `"full-body"` | 768 | The same table |

**What is sent** is `view`, one of the three outputs of the converter of RVM: `"composition"`, `"alpha"`,
which the window calls Mask, and `"foreground"`. The default green of `color` is also that of RVM. Blur and
pictures are not from RVM: they are what programs for calls have.

## Against others

The same networks with the programs that usually run them, on that laptop. Each time is the slowest of the fastest quarter, and
for the voice the one in the middle.

| | ONNX Runtime 1.27, on the processor | OpenVINO 2026.4, on the same GPU | Bloodcam |
| --- | --- | --- | --- |
| A picture of 1080p, Normal | 77 ms | 27 ms | 8.4 ms |
| A picture of 1080p, High | 258 ms | 47 ms | 33 ms |
| 10 ms of sound with Best, on one core | 4.7 ms | | 1.0 ms |

For the others it is only the network, with a small copy of 512x288 as Bloodcam, from numbers that are already in memory and
with 16 bits on the GPU. For Bloodcam it is all that `bloodcam bench` counts: to read the picture as the camera gives it, the
network, and to put the person over the new background.

## Limits

Nobody has tried these yet, so they may work or not:

- GPUs of AMD, and computers with two GPUs.
- arm64.
- Distributions that are not NixOS or Fedora. There, programs of Nix often need
  [nixGL](https://github.com/nix-community/nixGL) to find the driver of the GPU.
- The GPU and the NPU on Fedora, which has only been tried in a virtual machine, without them.
- A real camera that only gives MJPEG. A simulated one works.

It has been run on a laptop with an Intel GPU and NPU. On an NVIDIA RTX 3060 it has been measured, without a
camera or a window.

And these are known:

- The processor needs AVX2, or on arm64 the dot products of Armv8.2.
- The camera has to give NV12, I420, YUYV or MJPEG. MJPEG takes more work and has less detail, so with the same size
  and rate the others are taken first. The GPU reads it when it takes less than 4 bits for each pixel and is 4:2:0
  or 4:2:2 as cameras usually write them: 2x2 or 2x1 samples of light for one of each color. The processor reads the
  rest, such as the 4:2:2 of `ffmpeg`, which has 2x2 for 1x2, and is slower.
- `v4l2loopback` says whether somebody looks only since version 0.13. With an older one, the camera and the
  GPU do not rest.
- With a WirePlumber older than 0.5, programs do not take the virtual microphone by themselves: choose
  bloodcam in each one.
- When a GPU disappears, the program goes on with another engine. But if that GPU also draws the window, the
  window freezes.
- **+ Add** needs a desktop portal with a file chooser.
- The first time that the NPU sees a model or a size, its driver takes some seconds to get it ready.
- The first time that an NVIDIA GPU sees a model or a size, its driver goes on making the kernels better while they already
  work: on an RTX 3060, half a minute of one core. It keeps them in `~/.cache/nvidia` for the next time, once it ends.
