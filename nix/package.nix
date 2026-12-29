# The program, with its models, its icon and its entry in the menu of the desktop.
{
  pkgs,
  native,
  buildBloodPackage,
}:
let
  inherit (pkgs) lib;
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
  # The flake does it apart, so that who installs it does not wait for the tests.
  doCheck = false;
  env.BLOOD_CC = "${native.cc}/bin/clang";
  nativeBuildInputs = [
    pkgs.copyDesktopItems
    pkgs.makeWrapper
  ];
  desktopItems = [
    (pkgs.makeDesktopItem {
      # The name that the window gives itself, so that the desktop finds its icon.
      name = "bloodcam";
      desktopName = "bloodcam";
      comment = "Clean camera and microphone for your calls";
      exec = "bloodcam";
      icon = "bloodcam";
      categories = [
        "AudioVideo"
        "Video"
      ];
      keywords = [
        "webcam"
        "camera"
        "background"
        "blur"
        "microphone"
        "noise"
      ];
    })
  ];
  postInstall = ''
    mkdir -p $out/share/icons
    cp -r --no-preserve=mode ${../assets/hicolor} $out/share/icons/hicolor
    install -Dm644 -t $out/share/bloodcam/fonts ${../assets/fonts}/*.ttf ${../assets/fonts}/*.txt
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
