# The program, with its models, its icon and its entry in the menu of the desktop.
{
  pkgs,
  native,
  buildBloodPackage,
}:
let
  inherit (pkgs) lib;
  # What is the same in all the packages.
  shared = lib.fileset.toSource {
    root = ../.;
    fileset = lib.fileset.unions [
      ../LICENSE
      ../assets/bloodcam.desktop
      ../assets/fonts
      ../assets/hicolor
      ../packaging/install
    ];
  };
in
buildBloodPackage {
  pname = "bloodcam";
  version = builtins.head (
    builtins.match ".*\nconst VERSION: str = \"([^\"]+)\".*" (builtins.readFile ../app/main.blood)
  );
  src = lib.fileset.toSource {
    root = ../.;
    fileset = lib.fileset.unions [
      ../app
      ../pkg
      ../package.lock
      ../workspace.blood
    ];
  };
  entry = "bloodcam.main";
  # As in packaging/fedora/bloodcam.spec: a quarter smaller. CONTRIBUTING.md says what it costs.
  extraBuildFlags = [
    "--opt"
    "s"
    "--lto"
    "full"
  ];
  # The flake does it apart, so that who installs it does not wait for the tests.
  doCheck = false;
  env.BLOOD_CC = "${native.cc}/bin/clang";
  nativeBuildInputs = [ pkgs.makeWrapper ];
  postInstall = ''
    bash ${shared}/packaging/install $out
    wrapProgram $out/bin/bloodcam --prefix LD_LIBRARY_PATH : ${native.libraries} --set-default BLOODCAM_MODELS ${native.models}
  '';
  meta = {
    description = "Takes the background out of your webcam and the noise out of your microphone";
    homepage = "https://github.com/arch-fan/bloodcam";
    # Also that of the models of the camera.
    license = lib.licenses.gpl3Only;
    platforms = [
      "x86_64-linux"
      "aarch64-linux"
    ];
  };
}
