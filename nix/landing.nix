# The page of Bloodcam, as GitHub Pages has it: plain files, that a program in Blood writes.
{ buildBloodPackage }:
buildBloodPackage {
  pname = "bloodcam-landing";
  version = "0";
  src = ../landing;
  doLint = true;
  # It takes the icon of the program from beside it.
  postInstall = ''
    mkdir -p ../assets
    cp -r ${../assets/hicolor} ../assets/hicolor
    $out/bin/bloodcam-landing dist
    rm -r $out
    mv dist $out
  '';
  dontFixup = true;
}
