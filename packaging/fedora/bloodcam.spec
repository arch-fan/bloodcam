# `packaging/fedora/build` builds it, without the network: all the sources, and the packages of Blood, are in the image
# that Containerfile makes.
%global data %{_datadir}/bloodcam
%global helpers %{_libexecdir}/bloodcam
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
Source1:        blood-0.0.26-linux-x86_64.tar.gz
Source2:        rvm_mobilenetv3_fp32.onnx
Source3:        deepfilternet3.tar.gz
Source4:        dpdfnet2_48khz_hr.onnx
Source5:        dpdfnet8_48khz_hr.onnx
Source6:        LICENSE.DeepFilterNet-MIT
Source7:        LICENSE.Apache-2.0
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
blood build bloodcam.main -o ../bloodcam
chrpath --delete ../bloodcam

%install
install -Dp -m 755 bloodcam -t %{buildroot}%{_bindir}
install -Dp -m 644 %{SOURCE2} -t %{buildroot}%{data}
install -Dp -m 644 %{SOURCE4} %{SOURCE5} -t %{buildroot}%{data}/voice
mkdir %{buildroot}%{data}/voice/deepfilternet3
tar -xzf %{SOURCE3} -C %{buildroot}%{data}/voice/deepfilternet3 --strip-components=2 --no-same-owner --wildcards '*.onnx'
install -Dp -m 644 source/assets/fonts/*.ttf -t %{buildroot}%{data}/fonts
mkdir -p %{buildroot}%{_datadir}/icons
cp -r source/assets/hicolor %{buildroot}%{_datadir}/icons
install -Dp -m 644 source/assets/bloodcam.desktop -t %{buildroot}%{_datadir}/applications
install -Dp -m 644 %{SOURCE6} %{SOURCE7} %{_licensedir}/wgpu-native-static/LICENSE.libraries source/assets/fonts/*-OFL.txt -t licenses
install -p -m 644 blood/LICENSE licenses/LICENSE.Blood
install -p -m 644 blood/UNICODE-LICENSE.txt licenses/LICENSE.Unicode
cd source/packaging/fedora
install -Dp -m 755 add-camera -t %{buildroot}%{helpers}
install -Dp -m 644 bloodcam-camera.repo -t %{buildroot}%{data}
install -Dp -m 644 bloodcam-camera.service -t %{buildroot}%{_unitdir}
install -Dp -m 644 io.github.arch_fan.bloodcam.policy -t %{buildroot}%{_datadir}/polkit-1/actions
install -Dp -m 644 io.github.arch_fan.bloodcam.metainfo.xml -t %{buildroot}%{_metainfodir}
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
%license source/LICENSE licenses/*
%{_bindir}/bloodcam
%{helpers}
%{data}
%{_unitdir}/bloodcam-camera.service
%{_datadir}/applications/bloodcam.desktop
%{_datadir}/icons/hicolor/*/apps/bloodcam*.png
%{_datadir}/polkit-1/actions/io.github.arch_fan.bloodcam.policy
%{_metainfodir}/io.github.arch_fan.bloodcam.metainfo.xml
%ghost %{_sysconfdir}/yum.repos.d/bloodcam-camera.repo
