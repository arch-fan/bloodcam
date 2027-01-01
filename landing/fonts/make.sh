#!/usr/bin/env bash
# Makes the letters of the page from those of their authors: the signs of English and Spanish, and the notice of their
# license (../../assets/fonts). From the root of the repository, with fonttools and brotli:
#
#   landing/fonts/make.sh "$(nix build --no-link --print-out-paths nixpkgs#openmono-kinky)"
set -euo pipefail
out=$(dirname "$0")
slim() { pyftsubset "$1" --output-file="$out/$2.woff2" --flavor=woff2 --unicodes="$3" --layout-features=ccmp,locl,mark,mkmk,kern --no-hinting --name-IDs='*'; }
for face in SemiCondensed SemiCondensedMedium CondensedSemiBold; do
  slim "$(find "$1" -name "OpenMonoKinky-$face.ttf" | head -n 1)" "OpenMonoKinky-$face" U+20-7E,U+A0-FF,U+2013,U+2014,U+2018-201D,U+2026,U+2212 &
done
slim assets/fonts/Anton-Bloodcam.ttf Anton-Bloodcam '*' &
wait
