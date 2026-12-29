#!/usr/bin/env bash
# Makes the letters of the window from those of their authors: only the signs that English and the names of the
# devices need, without what the window does not use. For the others the system has its own.
# From the root of the repository, with fonttools (`nix shell nixpkgs#python3Packages.fonttools`):
#
#   assets/fonts/make.sh "$(nix build --no-link --print-out-paths nixpkgs#openmono-kinky)" Anton-Regular.ttf
#
# The second one is https://github.com/google/fonts/tree/main/ofl/anton
set -euo pipefail
out=$(dirname "$0")
signs=U+20-7E,U+A0-17F,U+2010-2027,U+2030-203A,U+20AC,U+2122,U+2190-2193,U+2212
slim() {
  pyftsubset "$1" --output-file="$out/$2" --unicodes="$3" --layout-features=ccmp,locl,mark,mkmk --no-hinting --notdef-outline --name-IDs='*'
}
open_mono() { slim "$(find "$1" -name "OpenMonoKinky-$2.ttf" | head -n 1)" "OpenMonoKinky-$2.ttf" "$3"; }
open_mono "$1" SemiCondensed "$signs" &
open_mono "$1" SemiCondensedMedium "$signs" &
# This one is only for the titles, which are words of the program.
open_mono "$1" CondensedSemiBold U+20-7E &
# And this one only for its name.
slim "$2" Anton-Bloodcam.ttf "$(printf 'U+%x,' "'B" "'l" "'o" "'d" "'c" "'a" "'m")" &
wait
