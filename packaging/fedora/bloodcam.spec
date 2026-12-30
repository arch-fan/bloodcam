# `packaging/build` builds it, without the network: all the sources, the models and the packages of Blood are in the image
# that packaging/Containerfile makes.
%global data %{_datadir}/bloodcam
%global helpers %{_libexecdir}/bloodcam
%global licenses %{_licensedir}/bloodcam
# Blood does not write what a debugger reads.
%global debug_package %{nil}
# What has changed is in CHANGELOG.md.
%undefine source_date_epoch_from_changelog
# The models are almost all of the size, and no level makes them smaller. The one of Fedora, 19, takes 20 s more for 1 %.
%global _binary_payload w9.zstdio

Name:           bloodcam
# `build` takes it from app/main.blood.
Version:        %{app_version}
Release:        1
Summary:        Clean camera and microphone for your calls
# The program and the models of the camera are GPL. DeepFilterNet3 is MIT or Apache, DPDFNet is Apache, the letters are
# OFL, Blood is MIT, and the rest is of the libraries of wgpu-native.
License:        GPL-3.0-only AND Apache-2.0 AND OFL-1.1 AND MIT AND (MIT OR Apache-2.0) AND (MIT OR Apache-2.0 OR Zlib) AND (BSD-2-Clause OR Apache-2.0 OR MIT) AND CC0-1.0 AND ISC AND Unicode-3.0 AND Zlib
URL:            https://github.com/arch-fan/bloodcam
Source0:        bloodcam.tar.gz
Source1:        blood-0.0.27-linux-x86_64.tar.gz
Source2:        LICENSE.DeepFilterNet-MIT
Source3:        LICENSE.Apache-2.0
ExclusiveArch:  x86_64

BuildRequires:  chrpath
BuildRequires:  clang
BuildRequires:  desktop-file-utils
BuildRequires:  libappstream-glib
BuildRequires:  lld
BuildRequires:  systemd-rpm-macros
BuildRequires:  pkgconfig(dbus-1)
BuildRequires:  pkgconfig(fontconfig)
BuildRequires:  pkgconfig(freetype2)
BuildRequires:  pkgconfig(harfbuzz)
BuildRequires:  pkgconfig(level-zero)
BuildRequires:  pkgconfig(libpipewire-0.3)
BuildRequires:  pkgconfig(wayland-client)
# pkg/ui leaves out all of the window without the headers of X11, although only Wayland is used.
BuildRequires:  pkgconfig(xcb)
BuildRequires:  pkgconfig(xkbcommon)
# From wgpu-native.spec.
BuildRequires:  wgpu-native-static

# The loader is opened by its name, so rpm does not see it. Mesa has a driver for almost every GPU, and one for the
# processor.
Requires:       vulkan-loader
Requires:       mesa-vulkan-drivers
Requires:       hicolor-icon-theme
Requires:       pipewire
# Since that version, programs hear the virtual microphone without choosing it.
Requires:       wireplumber >= 0.5
# The file chooser of the window.
Requires:       xdg-desktop-portal
# Downloads the model that is not here.
Requires:       curl
# For the button that adds the virtual camera: who asks for the password, and the key of RPM Fusion, which has the
# driver.
Requires:       polkit
Requires:       distribution-gpg-keys
%{?systemd_requires}
# With the NPU of an Intel processor.
Suggests:       intel-npu-driver
# The button installs it. This only says that it is for something, so that nobody takes it away while Bloodcam is here.
Suggests:       akmod-v4l2loopback

%description
It gives your calls a virtual camera and a virtual microphone, in any program.
Behind you there is a blur, a color or a picture of yours, and the noise around
you is left out. All the work is done on your computer.

It needs a processor with AVX2, as almost all since 2015.

%prep
%setup -q -c -T
mkdir source blood
tar -xzf %{SOURCE0} -C source
tar -xzf %{SOURCE1} -C blood
sed -i "s/@VERSION@/%{version}/; s/@DATE@/$(date -u +%%F)/" source/packaging/fedora/io.github.arch_fan.bloodcam.metainfo.xml

%build
export HOME=$PWD
mkdir -p cc/bin
cat >cc/clang.cfg <<END
$(pkg-config --cflags-only-I freetype2 harfbuzz dbus-1 libpipewire-0.3 | tr ' ' '\n' | sed -n 's/^-I/-isystem /p')
-DUI_LINUX_HAS_WGPU=1
-Wno-unused-command-line-argument
END
printf '#!/bin/sh\nexec /usr/bin/clang --config=%%s "$@"\n' "$PWD/cc/clang.cfg" >cc/bin/clang
chmod +x cc/bin/clang
export PATH=$PWD/blood:$PATH BLOOD_CC=$PWD/cc/bin/clang BLOOD_PKG_CACHE=%{_sourcedir}/packages BLOOD_OFFLINE=1
cd source
# A quarter smaller, as in nix/package.nix. CONTRIBUTING.md says what it costs.
blood build bloodcam.main --opt s --lto full -o ../bloodcam
chrpath --delete ../bloodcam

%install
source/packaging/install %{buildroot}%{_prefix}
install -Dp -m 755 bloodcam -t %{buildroot}%{_bindir}
cp -r --no-preserve=mode %{_sourcedir}/models/. %{buildroot}%{data}
install -p -m 644 %{SOURCE2} %{SOURCE3} %{_licensedir}/wgpu-native-static/LICENSE.libraries %{buildroot}%{licenses}
install -p -m 644 blood/LICENSE %{buildroot}%{licenses}/LICENSE.Blood
install -p -m 644 blood/UNICODE-LICENSE.txt %{buildroot}%{licenses}/LICENSE.Unicode
cd source/packaging/fedora
install -Dp -m 755 add-camera -t %{buildroot}%{helpers}
install -Dp -m 644 bloodcam-camera.repo -t %{buildroot}%{data}
install -Dp -m 644 bloodcam-camera.service -t %{buildroot}%{_unitdir}
install -Dp -m 644 io.github.arch_fan.bloodcam.policy -t %{buildroot}%{_datadir}/polkit-1/actions
install -Dp -m 644 io.github.arch_fan.bloodcam.metainfo.xml -t %{buildroot}%{_metainfodir}
# Who installs only the rpm gets the new versions too.
install -Dp -m 644 bloodcam.repo -t %{buildroot}%{_sysconfdir}/yum.repos.d
# The button writes it, and it goes away with the package.
install -Dp -m 644 /dev/null %{buildroot}%{_sysconfdir}/yum.repos.d/bloodcam-camera.repo

%check
desktop-file-validate %{buildroot}%{_datadir}/applications/bloodcam.desktop
appstream-util validate-relax --nonet %{buildroot}%{_metainfodir}/*.xml
# Nothing of where it was built, and no library that is missing. `sh -e` does not stop at what has only a `!`.
! grep -qaF "$PWD" %{buildroot}%{_bindir}/bloodcam || exit 1
! ldd %{buildroot}%{_bindir}/bloodcam | grep 'not found' || exit 1
%{buildroot}%{_bindir}/bloodcam --help >/dev/null

%post
%systemd_post bloodcam-camera.service

%preun
%systemd_preun bloodcam-camera.service

%postun
%systemd_postun bloodcam-camera.service

%files
%license %{licenses}
%{_bindir}/bloodcam
%{helpers}
%{data}
%{_unitdir}/bloodcam-camera.service
%{_datadir}/applications/bloodcam.desktop
%{_datadir}/icons/hicolor/*/apps/bloodcam*.png
%{_datadir}/polkit-1/actions/io.github.arch_fan.bloodcam.policy
%{_metainfodir}/io.github.arch_fan.bloodcam.metainfo.xml
%config(noreplace) %{_sysconfdir}/yum.repos.d/bloodcam.repo
%ghost %{_sysconfdir}/yum.repos.d/bloodcam-camera.repo
