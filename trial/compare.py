"""Compares what was recorded in a trial: files of f32 at 48000 Hz."""

import sys

import numpy as np

RATE = 48000
PIECE = RATE // 10


def read(path):
    return np.fromfile(path, np.float32).astype(float)


def pieces(x):
    """Those with enough sound to compare. The start is left out: there it still goes from one state to another."""
    for at in range(RATE, len(x) - PIECE, PIECE):
        if np.sqrt((x[at : at + PIECE] ** 2).mean()) > 0.004:
            yield x[at : at + PIECE]


def likeness(x, y):
    """How much of each piece of x is somewhere in y, from 0 to 1. A recorder that comes late only moves a piece."""
    size = 1 << int(np.ceil(np.log2(len(y) + PIECE)))
    spectrum = np.fft.rfft(y, size)
    total = np.concatenate(([0], np.cumsum(y**2)))
    energy = total[PIECE:] - total[:-PIECE]
    for piece in pieces(x):
        found = np.fft.irfft(spectrum * np.conj(np.fft.rfft(piece, size)), size)[: len(energy)]
        yield (found / np.sqrt(energy * (piece**2).sum() + 1e-9)).max()


what, x = sys.argv[1], read(sys.argv[2])
if what in ("same", "unlike"):
    like = np.array(list(likeness(x, read(sys.argv[3]))))
    part = (like > 0.99).mean() if len(like) else 0
    print(f"  {part:.0%} of {len(like)} pieces of {sys.argv[2]} are in {sys.argv[3]}")
    right = len(like) >= 10 and (part > 0.9 if what == "same" else part == 0)
elif what == "silent":
    print(f"  the loudest of {len(x) / RATE:.1f} s of {sys.argv[2]} is {np.abs(x).max(initial=0)}")
    right = len(x) > RATE and not x.any()
else:
    # From the first sound to the last one, how long there is nothing at all.
    edges = np.flatnonzero(x)
    longest = np.diff(edges).max(initial=0) / RATE * 1000 if len(edges) else np.inf
    print(f"  the longest hole of {sys.argv[2]} is of {longest:.1f} ms")
    # The call needs some turns of PipeWire to go from one program to the other: 5 ms most times, and up to 41.
    right = longest < 80
sys.exit(not right)
