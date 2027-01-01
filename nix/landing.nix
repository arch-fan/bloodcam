# The page of Bloodcam, as GitHub Pages has it: plain files, that a program in Blood writes. What moves in it is in Blood too,
# as WebAssembly.
{ pkgs, buildBloodPackage }:
let
  # What plays its sounds: the only part of blood-web that is not in what Blood takes of it. It is that of the commit in the
  # lock, and its name has the commit, so that it is taken again with another one: if the hash is not right then, Nix says it.
  commit = builtins.head (
    builtins.match ".*/blood-web[.]git\"[^}]*commit: \"([0-9a-f]+)\".*" (
      builtins.readFile ../landing/package.lock
    )
  );
  audio = pkgs.fetchurl {
    name = "blood-audio-${commit}.min.js";
    url = "https://raw.githubusercontent.com/anomalyco/blood-web/${commit}/js/blood-audio.min.js";
    hash = "sha256-s/u8b8tDFJZkBQvAZtDONnLCcbJOXG3DhdFv85DKoYs=";
  };
  live = buildBloodPackage {
    pname = "live";
    version = "0";
    src = ../landing;
    entry = "live.bw_call";
    emit = "cdylib";
    target = "wasm32-unknown-unknown";
    extraBuildFlags = [
      "--opt"
      "z"
      "--lto"
      "full"
      "--strip-blame"
    ];
    # The page checks both.
    doCheck = false;
  };
in
buildBloodPackage {
  pname = "bloodcam-landing";
  version = "0";
  src = ../landing;
  doLint = true;
  # It takes the icon of the program from beside it.
  postInstall = ''
    mkdir -p ../assets
    cp -r ${../assets/hicolor} ../assets/hicolor
    cp ${live}/lib/live.wasm .
    cp ${audio} blood-audio.min.js
    $out/bin/bloodcam-landing dist
    rm -r $out
    mv dist $out
  '';
  dontFixup = true;
  passthru = { inherit audio; };
}
