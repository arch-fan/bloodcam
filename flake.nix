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
      self,
      nixpkgs,
      blood-nix,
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
      packages = each (
        {
          pkgs,
          native,
          blood,
          ...
        }:
        {
          default = import ./nix/package.nix {
            inherit pkgs native;
            inherit (blood) buildBloodPackage;
          };
          trial = import ./nix/trial.nix { inherit pkgs; };
          landing = import ./nix/landing.nix {
            inherit pkgs;
            inherit (blood) buildBloodPackage;
          };
        }
      );

      formatter = each ({ tools, ... }: tools.format);

      # All that can be checked without a GPU, a camera or a sound card.
      checks = each (
        { pkgs, tools, ... }:
        let
          package = self.packages.${pkgs.stdenv.hostPlatform.system}.default;
          # Runs something where the package is built, with its compiler, libraries and dependencies.
          run =
            name: attributes:
            package.overrideAttrs (
              {
                name = "bloodcam-${name}";
                installPhase = "touch $out";
                dontFixup = true;
              }
              // attributes
            );
        in
        {
          inherit package;
          inherit (self.packages.${pkgs.stdenv.hostPlatform.system}) landing;
          lint = run "lint" {
            src = self;
            nativeBuildInputs = package.nativeBuildInputs ++ [ tools.lint ];
            buildPhase = "bloodcam-lint";
          };
          # Without any test, `blood test` fails.
          test = run "test" {
            buildPhase = "if grep -rq --include='*.blood' '^test ' .; then blood test; fi";
          };
        }
      );

      homeModules.default = import ./nix/home.nix self.packages;
      nixosModules.default = ./nix/nixos.nix;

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
            env = native.compiler;
            packages = [
              pkgs.v4l-utils
              pkgs.cocogitto
              tools.format
              tools.lint
            ]
            ++ tools.linters;
            BLOODCAM_MODELS = native.models;
            BLOODCAM_AUDIO = self.packages.${pkgs.stdenv.hostPlatform.system}.landing.audio;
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
