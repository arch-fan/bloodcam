# What the program needs that is not Blood: the libraries, a C compiler that finds them, and the models.
{ pkgs }:
let
  inherit (pkgs) lib;
  llvm = pkgs.llvmPackages;
  wgpu-native = pkgs.wgpu-native.overrideAttrs (old: {
    patches = old.patches or [ ] ++ [ ../packaging/wgpu-native.patch ];
    # Nothing goes back through its calls when it fails: it ends. As in packaging/wgpu-native.spec.
    env = old.env // {
      RUSTFLAGS = "-Cforce-unwind-tables=no";
    };
    stripAllList = [ "lib" ];
    # What packaging/wgpu-native.spec changes in the libraries that it is made with, and why.
    postPatch = (old.postPatch or "") + ''
      grep -l ' _shader_module: ' "$cargoDepsCopy"/*/wgpu-core-*/src/{pipeline,device/resource}.rs |
        xargs sed -i '/ _shader_module: /d'
      patch -d "$cargoDepsCopy"/source-registry-0 -p1 <${../packaging/wgpu-native.crates.patch}
    '';
  });
  # What pkg/ui and pkg/wgpu compile and link against, and the library of pkg/pipewire.
  libs = with pkgs; [
    wgpu-native
    wayland
    libxkbcommon
    # Without its headers pkg/ui leaves out all of the window, although only Wayland is used.
    libxcb
    harfbuzz
    fontconfig
    freetype
    dbus
    pipewire
  ];
  # The models, from the table of the program: for each file, its checksum and its address.
  table = lib.pipe ../app/models.blood [
    builtins.readFile
    (lib.splitString "\n")
    (map (builtins.match "([^ ]+) [0-9]+ ([0-9a-f]{64}) (https://[^ ]+)"))
    (lib.filter (line: line != null))
  ];
  model =
    line:
    let
      file = lib.elemAt line 0;
      source = pkgs.fetchurl {
        sha256 = lib.elemAt line 1;
        url = lib.elemAt line 2;
      };
    in
    if lib.hasSuffix ".tar.gz" file then
      lib.nameValuePair (lib.removeSuffix ".tar.gz" file) (
        pkgs.runCommand (baseNameOf file) { } ''
          mkdir $out
          tar -xzf ${source} -C $out --strip-components=2 --wildcards '*.onnx'
        ''
      )
    else
      lib.nameValuePair file source;
  # No C reads those of PipeWire.
  headers = map lib.getDev (lib.remove pkgs.pipewire libs ++ [ pkgs.stdenv.cc.libc ]);
  links = lib.concatMapStringsSep " " (p: "-L${lib.getLib p}/lib") libs;
in
rec {
  # wgpu-native opens the Vulkan loader by name, and pkg/npu that of Level Zero.
  libraries = lib.makeLibraryPath (
    libs
    ++ [
      pkgs.vulkan-loader
      pkgs.level-zero
    ]
  );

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

  # What `blood` reads to compile. With a BLOOD_CC of ours, blood-nix does not choose the LLVM inside of the compiler,
  # which takes a third of the time, so here it is asked for. The C, what links and `--lto` still use that clang.
  compiler = {
    BLOOD_CC = "${cc}/bin/clang";
    BLOOD_DEV_CC = "libllvm";
    BLOOD_RELEASE_CC = "libllvm";
    BLOOD_TEST_CC = "libllvm";
  };

  # The models, as their authors publish them, in the places where the program looks for them.
  models = pkgs.linkFarm "bloodcam-models" (lib.listToAttrs (map model table));
}
