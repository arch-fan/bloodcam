# The page of Bloodcam

How to change it is in [CONTRIBUTING.md](../CONTRIBUTING.md#the-page). `words.blood` has all that it says, and `page.blood` in
what order.

`live` is what moves, each part with its state, its drawing and its tests: `film.blood` is the recording of the window,
`player.blood` the sound, `eye.blood` the eye of the tray and `race.blood` the times. They are one file of WebAssembly, that comes
when one of them is near. The rooms, the ways to install it and the buttons to copy are the actions of blood-web, which need none.

The only JavaScript is that of blood-web. Its part that plays sounds does not come with the package, so `nix/landing.nix` takes it
from the commit in `package.lock`. `main.blood` puts one line before it, for an iPhone in silence.

## What it shows

The pictures and the sounds are what the program gives, and not a drawing of it:

- **The window** is a recording of version 0.3.0, with quality High and noise removal Best, in a desktop of its own as that of
  `trial/trial`. A virtual camera gave it the bust, which sways because it was cut out and moved over its room, and the voice is that
  of Moby Dick. `window` is for a wide screen and `window-phone` for a phone, each one in AV1 and in H.264. `assets/demo.webp` is
  the same recording.
- **The room** is a still of the recording before that one, `git show a8dc060:assets/demo.webp`, enlarged with Real-ESRGAN.
  **Blur** and **Color** are that still through the camera of Bloodcam, with quality High, which also cut out the statue.
  **Picture** is another still of it, enlarged too. The bust, its room and the studio are made with models of
  [Poly Haven](https://polyhaven.com), in the public domain.
- **The sounds** are a voice with a restaurant 5 decibels under it, before and after noise removal Best. Each file of
  `sounds` has both, joined with `pack.blood`. The page takes them apart while it plays them, and its wave comes from them.
- **The times** are those of [docs/models.md](../docs/models.md#against-others).
- **The eyes** are those of the tray, made larger with `assets/icon.py`.
- **The letters** are those of the window, with the signs that Spanish needs: `fonts/make.sh`.

| | By | License |
| --- | --- | --- |
| [Moby Dick, chapter 1](https://archive.org/details/moby_dick_librivox) | Stewart Wills, for LibriVox | Public domain |
| [Don Quijote, chapter 1](https://archive.org/details/don_quijote_vol1_0706_librivox) | LibriVox | Public domain |
| [Restaurant ambience](https://commons.wikimedia.org/wiki/File:Restaurant_ambience.ogg) | stephan, for PDSounds | Public domain |
| [The library in the gallery of the window](https://commons.wikimedia.org/wiki/File:Abbotsford_House_Study_Room.jpg) | Michael D Beckwith | CC0 |
| The signs of Fedora, NixOS, Linux and GitHub | [Simple Icons](https://simpleicons.org) | CC0 |
