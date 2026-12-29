# For NixOS: the virtual camera in which the program puts its result, that only root can make.
{
  config,
  lib,
  pkgs,
  ...
}:
let
  cfg = config.programs.bloodcam;
  # Some kernels bring the module inside, as that of CachyOS, and then their packages do not have it.
  loopback = config.boot.kernelPackages.v4l2loopback or null;
  tools = if loopback == null then pkgs.linuxPackages.v4l2loopback else loopback;
in
{
  options.programs.bloodcam = {
    enable = lib.mkEnableOption "the virtual camera of bloodcam";
    device = lib.mkOption {
      type = lib.types.ints.between 0 255;
      default = 60;
      description = "The number of its `/dev/video`.";
    };
  };
  config = lib.mkIf cfg.enable {
    boot = {
      extraModulePackages = lib.optional (loopback != null) loopback;
      kernelModules = [ "v4l2loopback" ];
      # Without this it makes one more, that nobody uses. Before the options of others, so that theirs win.
      extraModprobeConfig = lib.mkBefore "options v4l2loopback devices=0";
    };
    systemd.services.bloodcam-device = {
      description = "Virtual camera of bloodcam";
      wantedBy = [ "multi-user.target" ];
      after = [ "systemd-modules-load.service" ];
      serviceConfig = {
        Type = "oneshot";
        RemainAfterExit = true;
      };
      # 17: the device is already there.
      script = "${tools.bin}/bin/v4l2loopback-ctl add --name bloodcam --exclusive-caps=1 ${toString cfg.device} || [ $? -eq 17 ]";
    };
  };
}
