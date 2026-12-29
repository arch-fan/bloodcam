{
  description = "The background out of your webcam and the noise out of your microphone";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    # The compiler of Blood, and how to build a package with it.
    blood-nix = {
      url = "github:grisetio/blood-nix";
      inputs.nixpkgs.follows = "nixpkgs";
    };
  };

  outputs =
    {
      nixpkgs,
      blood-nix,
      ...
    }:
    let
      each =
        f:
        nixpkgs.lib.genAttrs [ "x86_64-linux" "aarch64-linux" ] (
          system:
          f rec {
            pkgs = nixpkgs.legacyPackages.${system};
            native = import ./nix/native.nix { inherit pkgs; };
            blood = blood-nix.lib.${system};
            tools = import ./nix/tools.nix { inherit pkgs; };
          }
        );
    in
    {
      formatter = each ({ tools, ... }: tools.format);

      devShells = each (
        {
          pkgs,
          native,
          blood,
          tools,
        }:
        {
          default = blood.mkDevShell {
            src = ./.;
            packages = [
              pkgs.v4l-utils
              pkgs.cocogitto
              tools.format
              tools.lint
            ]
            ++ tools.linters;
            BLOOD_CC = "${native.cc}/bin/clang";
            BLOODCAM_MODELS = native.models;
            LD_LIBRARY_PATH = native.libraries;
            # The hooks of Git that cog.toml has, only when the shell is opened in this repository.
            shellHook = ''
              if cmp --quiet cog.toml ${./cog.toml}; then cog install-hook --all --overwrite; fi
            '';
          };
        }
      );
    };
}
