# Tries the program by hand without a real microphone: trial/trial says how.
{ pkgs }:
let
  # A voice with a fan beside it, and a room where the microphone hears hardly anything.
  sounds =
    pkgs.runCommand "bloodcam-trial-sounds"
      {
        nativeBuildInputs = [
          pkgs.espeak-ng
          pkgs.sox
        ];
      }
      ''
        mkdir $out
        espeak-ng -v en-us -s 150 -w said.wav "The birch canoe slid on the smooth planks. Glue the sheet to the dark blue background. \
        It is easy to tell the depth of a well. These days a chicken leg is a rare dish. Rice is often served in round bowls."
        sox -R said.wav -r 48000 -c 1 -b 16 voice-alone.wav gain -n -12 pad 0 1 repeat 5 trim 0 60
        sox -R -n -r 48000 -c 1 -b 16 noise.wav synth 60 pinknoise vol 0.1
        sox -R noise.wav $out/quiet.wav vol 0.01
        sox -R -m -v 1 voice-alone.wav -v 1 noise.wav -b 16 $out/voice.wav
      '';
in
pkgs.writeShellApplication {
  name = "trial";
  runtimeInputs = [
    pkgs.bubblewrap
    pkgs.dbus
    pkgs.grim
    pkgs.pipewire
    pkgs.sway-unwrapped
    pkgs.wireplumber
    pkgs.wtype
    (pkgs.python3.withPackages (p: [ p.numpy ]))
  ];
  text = ''
    export SOUNDS=${sounds} TOOLS=${../trial}
    exec bash ${../trial}/trial "$@"
  '';
}
