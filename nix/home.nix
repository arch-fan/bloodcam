# For Home Manager: the program, its settings and the pictures of the background. The window only reads them.
packages:
{
  config,
  lib,
  pkgs,
  ...
}:
let
  cfg = config.programs.bloodcam;
  toml = pkgs.formats.toml { };
  file = toml.generate "bloodcam.toml" cfg.settings;
in
{
  options.programs.bloodcam = {
    enable = lib.mkEnableOption "bloodcam";
    package = lib.mkOption {
      type = lib.types.nullOr lib.types.package;
      default = packages.${pkgs.stdenv.hostPlatform.system}.default;
      defaultText = lib.literalMD "that of the flake";
      description = "The program to install, or `null` for only its settings.";
    };
    autostart = lib.mkOption {
      type = lib.types.bool;
      default = true;
      description = "Whether it starts with the desktop, with only its icon in the tray.";
    };
    images = lib.mkOption {
      type = lib.types.listOf lib.types.path;
      default = [ ];
      example = lib.literalExpression "[ ./office.jpg ./backgrounds ]";
      description = "Pictures for the background, or folders of them.";
    };
    settings = lib.mkOption {
      inherit (toml) type;
      default = { };
      example = {
        background = "blur";
        blur = 40;
      };
      description = "What `config.toml` says: the options of `bloodcam --help`, by their names.";
    };
  };
  config = lib.mkIf cfg.enable {
    home.packages = lib.mkIf (cfg.package != null) [ cfg.package ];
    # "${i}" puts a path of the flake in the store, and leaves a string as it is.
    programs.bloodcam.settings = lib.mkIf (cfg.images != [ ]) { images = map (i: "${i}") cfg.images; };
    xdg.configFile."bloodcam/config.toml" = lib.mkIf (cfg.settings != { }) { source = file; };
    systemd.user.services.bloodcam = lib.mkIf (cfg.autostart && cfg.package != null) {
      Unit = {
        Description = "Bloodcam, with its icon in the tray";
        PartOf = [ "graphical-session.target" ];
        After = [ "graphical-session.target" ];
        # The settings are only read at the start.
        X-Restart-Triggers = [ "${file}" ];
      };
      Service = {
        ExecStart = "${cfg.package}/bin/bloodcam --no-window";
        # "Quit" in the menu is not a failure.
        Restart = "on-failure";
      };
      Install.WantedBy = [ "graphical-session.target" ];
    };
  };
}
