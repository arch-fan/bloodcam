# What keeps this repository in order: the format of its files, and its linters.
{ pkgs }:
rec {
  # `nix fmt`.
  format = pkgs.treefmt.withConfig {
    runtimeInputs = [
      pkgs.clang-tools
      pkgs.nixfmt
      pkgs.taplo
      pkgs.yamlfmt
    ];
    # Not that of Git, which is not there when `nix flake check` runs it.
    settings.tree-root-file = "flake.nix";
    settings.formatter = {
      # Blood has no formatter. This only takes away the space at the end of the lines.
      blood = {
        command = "sh";
        options = [
          "-c"
          "grep -l ' $' \"$@\" | xargs -r sed -i 's/ *$//'"
          "--"
        ];
        includes = [ "*.blood" ];
      };
      c = {
        command = "clang-format";
        options = [ "-i" ];
        includes = [ "*.c" ];
      };
      nix = {
        command = "nixfmt";
        includes = [ "*.nix" ];
      };
      toml = {
        command = "taplo";
        options = [ "format" ];
        includes = [ "*.toml" ];
      };
      yaml = {
        command = "yamlfmt";
        options = [
          "-formatter"
          "retain_line_breaks_single=true"
        ];
        includes = [ "*.yml" ];
      };
    };
  };

  linters = [
    pkgs.actionlint
    pkgs.deadnix
    pkgs.shellcheck
    pkgs.statix
    pkgs.typos
    pkgs.zizmor
  ];

  # The format, Nix, the workflows, the spelling and Blood. The hook of Git and `nix flake check` run it.
  lint =
    let
      # What `blood lint` says of code that is right as it is. Blood has nothing to write that in the
      # code, and to turn off a rule would also hide what is new.
      known = pkgs.writeText "known" ''
        empty_catch_swallow bloodcam.say
        silent_try_discard portal.Chooser.close
      '';
    in
    pkgs.writeShellApplication {
      name = "bloodcam-lint";
      runtimeInputs = [
        format
        pkgs.jq
      ]
      ++ linters;
      text = ''
        treefmt --quiet --no-cache --fail-on-change
        statix check
        deadnix --fail
        actionlint .github/workflows/*.yml
        zizmor --quiet --offline .
        shellcheck packaging/{build,install,sign,fedora/add-camera} trial/trial landing/build
        typos

        blood check
        # 1 is that it has something to say.
        said=$(blood lint --json) || [ $? -eq 1 ]
        jq -r '[.findings[] | "\(.rule) \(.def_name)"] | sort[]' <<<"$said" | diff ${known} - || {
          echo "What has > is new: \`blood lint\` explains it. What has < is gone: take it out of nix/tools.nix." >&2
          exit 1
        }
      '';
    };
}
