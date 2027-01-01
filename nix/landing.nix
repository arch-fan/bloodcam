# The page of Bloodcam, as GitHub Pages has it: plain files, that a program in Blood writes. What moves in it is in Blood too,
# as WebAssembly.
{ buildBloodPackage }:
let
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
    $out/bin/bloodcam-landing dist
    rm -r $out
    mv dist $out
  '';
  dontFixup = true;
}
