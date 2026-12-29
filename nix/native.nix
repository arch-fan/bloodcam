# What the program needs that is not Blood: the libraries, a C compiler that finds them, and the models.
{ pkgs }:
let
  inherit (pkgs) lib;
  llvm = pkgs.llvmPackages;
  # With https://github.com/gfx-rs/wgpu-native/pull/650, which nobody has merged yet. Without it the
  # library ends the program when a GPU disappears.
  wgpu-native = pkgs.wgpu-native.overrideAttrs (old: {
    patches = old.patches or [ ] ++ [
      (pkgs.fetchpatch {
        url = "https://github.com/gfx-rs/wgpu-native/compare/418b61e84a87cfb3230f11f89ec7230b43dd6f8d...f5a76d821b19a01298cb65108b0c3e4f8d4b7aa0.diff";
        includes = [ "src/lib.rs" ];
        hash = "sha256-ZOzYRzJ6lh8s2x00VhJU150iN4txE2Rh/1gxLkFKdPc=";
      })
    ];
  });
  # What pkg/ui, pkg/wgpu, pkg/npu and pkg/pipewire compile and link against.
  libs = with pkgs; [
    wgpu-native
    wayland
    libxkbcommon
    libxcb
    harfbuzz
    fontconfig
    freetype
    dbus
    level-zero
    pipewire
  ];
  video =
    name: hash:
    pkgs.fetchurl {
      url = "https://github.com/PeterL1n/RobustVideoMatting/releases/download/v1.0.0/rvm_${name}_fp32.onnx";
      inherit hash;
    };
  voice =
    name: hash:
    pkgs.fetchurl {
      url = "https://huggingface.co/Ceva-IP/DPDFNet/resolve/dd6818d00f50c836fed43a6243ebe49116de5964/onnx/${name}.onnx";
      inherit hash;
    };
  headers = map lib.getDev (libs ++ [ pkgs.stdenv.cc.libc ]);
  links = lib.concatMapStringsSep " " (p: "-L${lib.getLib p}/lib") libs;
in
rec {
  # wgpu-native opens the Vulkan loader by name, and pkg/npu that of Level Zero.
  libraries = lib.makeLibraryPath (libs ++ [ pkgs.vulkan-loader ]);

  # Blood lets the C of a package of others read only the headers of /usr/include, which NixOS
  # does not have, and of the folder of the compiler. So this compiler has them in its own
  # folder, as copies, because Blood follows links to see where a header is.
  cc = pkgs.runCommand "blood-cc" { } ''
    mkdir -p $out/bin $out/include $out/lib/clang
    for d in ${toString headers}; do
      cp -rL --no-preserve=mode --update=none $d/include/. $out/include
    done
    cp -L --no-preserve=mode ${lib.getLib pkgs.dbus}/lib/dbus-1.0/include/dbus/*.h $out/include/dbus-1.0/dbus
    cp -rL --no-preserve=mode ${lib.getLib llvm.clang-unwrapped}/lib/clang/*/include $out/lib/clang
    # What has $ is only for when it links: with it in every call, `clang -v` fails, and Blood then keeps
    # nothing of a build for the next one.
    cat > $out/clang.cfg <<END
    -nostdinc
    -isystem $out/lib/clang/include
    -isystem $out/include
    -isystem $out/include/freetype2
    -isystem $out/include/harfbuzz
    -isystem $out/include/dbus-1.0
    -isystem $out/include/pipewire-0.3
    -isystem $out/include/spa-0.2
    -DUI_LINUX_HAS_WGPU=1
    -Wno-unused-command-line-argument
    ${links}
    \$-Wl,-rpath,${libraries}
    END
    cat > $out/bin/clang <<END
    #!${pkgs.runtimeShell}
    exec ${llvm.clang}/bin/clang --config=$out/clang.cfg "\$@"
    END
    chmod +x $out/bin/clang
  '';

  # The models, as their authors publish them, in the places where the program looks for them.
  models = pkgs.linkFarm "bloodcam-models" {
    # Robust Video Matting, which takes out the background. GPL 3.0.
    "rvm_mobilenetv3_fp32.onnx" =
      video "mobilenetv3" "sha256-iNRTEpcRj1lb8v1g9vVmrsLlWTk4AtH0NsOA8Mu9KCg=";
    "rvm_resnet50_fp32.onnx" = video "resnet50" "sha256-JdswD8tu4n+UGhtSyXhW6NHxPH81gX+BphL4mvDoqFw=";
    # DeepFilterNet3 and DPDFNet, which take out the noise. MIT or Apache 2.0, and Apache 2.0.
    "voice/deepfilternet3" = pkgs.fetchzip {
      url = "https://github.com/Rikorose/DeepFilterNet/raw/7b14b895fe7fc42cab72b4a4c1e49c982bd6404b/models/DeepFilterNet3_onnx.tar.gz";
      stripRoot = false;
      postFetch = "mv $out/tmp/export/*.onnx $out; rm -r $out/tmp";
      hash = "sha256-zoE7ywMNhbWcNi1ejoPBlHN+NepL0h5pKmfK0zyFAuU=";
    };
    "voice/dpdfnet2_48khz_hr.onnx" =
      voice "dpdfnet2_48khz_hr" "sha256-fwV1pc7Auk/9j4vWV+BtAH5MzdlV12+quSK50ykdwUs=";
    "voice/dpdfnet8_48khz_hr.onnx" =
      voice "dpdfnet8_48khz_hr" "sha256-ezr7smCgj+mvPRbjvamSlxvh5+lR0d7nwtI19cQ/VjE=";
  };
}
