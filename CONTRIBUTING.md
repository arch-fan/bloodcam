# Contributing

If something does not work, open an issue with what `bloodcam bench` prints.

To change the program, you need Nix:

```sh
nix develop              # The compiler, the libraries, the models and the linters. It installs the hooks of Git
blood run bloodcam.main -- --background blur
nix fmt                  # Formats everything
bloodcam-lint            # What the hook runs before each commit
nix flake check          # The linters, the tests and the package, as in GitHub
packaging/build          # The rpm and the archive, in dist/. It only needs docker or podman
```

`blood run` builds and runs it at once. `blood build bloodcam.main -o bloodcam` takes longer and gives the
fast one. The packages add `--opt s --lto full`, which takes most of a minute more, and gives one a quarter
smaller. The camera is as fast. The voice is too where the processor has VNNI, and where it has not, each 10 ms of
sound take up to 30 µs more, and Best about 15 ms more to be read. Blood does not unroll most loops there, so the
curves and the products of `pkg/voice` are written step by step: in a loop, Good took more than 3 times as long.
The compiler, and how the package is built, come from [blood-nix](https://github.com/grisetio/blood-nix).

- Tests are in `*_tests.blood`, beside what they test. They run where there is no GPU, camera or sound
  card, so what needs one is tried by hand. Say in the pull request with which hardware you tried it.
- `nix run .#trial -- look` opens `./bloodcam` in a desktop of its own, with a microphone and headphones that are not
  real, and takes pictures of it. Other trials measure what the window costs, look whether the sound is right, and open a
  version over another one: `trial/trial` has them all. There is no camera in it. Run it from `nix develop`.
- `blood lint` gives some messages about code that is right. They are in `nix/tools.nix`, and any other
  one fails.
- The messages of the commits follow [Conventional Commits](https://www.conventionalcommits.org), because
  the versions and the changelog are made from them. `feat` and `fix` make a version, and what is written
  after them is what people read in the release.
- What you send is under the license of the project, the [GPL 3.0](LICENSE).

## Packages

Each one does one thing and can be read alone.

| Package | |
| --- | --- |
| `app` | The program: its window, and a thread for each of the camera, the microphone, the tray and the pictures |
| `pkg/look` | The colors, the letters and the controls of the window |
| `pkg/samples` | All those controls in one page, to look at them: `blood run samples.main -- assets/fonts` |
| `pkg/rvm` | Runs the model of the camera: plans the network, joins its steps, and writes a shader for each |
| `pkg/wgpu` | Compute on the GPU, over `wgpu-native`. The bindings of a shader are derived from a struct |
| `pkg/npu` | Runs a part of a model on an NPU of Intel, over Level Zero |
| `pkg/voice` | Takes the noise out of a voice, 10 ms at a time, on one core of the processor |
| `pkg/onnx` | Reads an ONNX file: the operations of a network and its weights |
| `pkg/v4l2` | Cameras and virtual cameras |
| `pkg/pipewire` | The microphones, and the virtual one that other programs hear |
| `pkg/tray` | An icon in the system tray, with its menu. Says whether the desktop shows it |
| `pkg/portal` | The file chooser of the desktop |
| `pkg/dbus` | Talks with the other programs of the session, without libdbus. How D-Bus writes a struct is derived from it |

What runs the model of the camera is an engine: one for each GPU, and one for the NPU.
`pkg/rvm/engine.blood` has how to list them, get a part of the model ready, run it and close it. A new kind
of engine is a package of its own and its case in that file.

C is only where Blood cannot do it or would do it worse, and each file says why at the top.

## Packages

All of them are made from the same things, so a change is done once:

- `app/models.blood` has the models: their addresses and their checksums.
- `packaging/install` puts the icons, the entry of the menu, the letters and the licenses.
- `packaging/build` builds the program once, for the rpm and for the archive, which is what the rpm has without what only
  works on Fedora.

Nix builds the program with its own compiler and libraries, in `nix/`.

## The page

[The page](https://arch-fan.github.io/bloodcam/) is in `landing`, in English and in Spanish. It is made with
[blood-web](https://github.com/anomalyco/blood-web), and nothing of the program needs it: it has a lock of its own. What moves
in it is in `landing/live`, in Blood too: the same code writes it in the page and runs in the browser, as WebAssembly.

```sh
cd landing
./build           # Writes it in landing/dist
blood test        # Also what moves, without a browser
blood pkg update  # Takes what `rev` says in both package.blood, after changing it
```

After that update, if Nix says that the hash of `blood-audio` is another, put the one that it got in `nix/landing.nix`.

It is made for `/bloodcam/`, so to look at it serve a folder where `bloodcam` is a link to `landing/dist`. A change is
published once it is in `main`. [Where its pictures and sounds come from](landing/README.md).

## Release

In GitHub, **Actions → Release → Run workflow**, on `main`:

1. [cocogitto](https://docs.cocogitto.io) chooses the version, and makes a commit that writes it in `app/main.blood` and in
   the changelog.
2. The rpm and the archive are built from that commit. At the same time it is checked, if the last commit of `main` has
   not passed the checks yet.
3. `packaging/sign` signs them, with two subkeys that only the runs from `main` can read. The public keys are in
   `packaging/keys`.
4. `main`, `stable` and the tag go to that commit in one push, and the release is published with them. If `main` has
   moved meanwhile, nothing is pushed or published: run it again.
5. The index for the `dnf` of Fedora goes to GitHub Pages with the page, because there they are one site. The rpm that it
   names is that of the release, which also has the index, in `repository.tar.gz`: each change of the page publishes it
   again.

`stable` is the branch that people have in their flakes. Only the release moves it.
