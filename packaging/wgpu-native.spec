# Fedora does not have wgpu-native. This package is only for building fedora/bloodcam.spec, and is not published.
%global debug_package %{nil}
# Fast, because nobody downloads it.
%global _binary_payload w1.zstdio

Name:           wgpu-native
Version:        29.0.1.1
Release:        1
Summary:        WebGPU for programs that are not Rust
License:        MIT OR Apache-2.0
URL:            https://github.com/gfx-rs/wgpu-native
Source0:        wgpu-native-%{version}.tar.gz
Source1:        webgpu-headers.tar.gz
Patch0:         wgpu-native.patch

BuildRequires:  cargo
BuildRequires:  clang-devel

%description
%{summary}.

%package static
Summary:        %{summary}

%description static
%{summary}.

%prep
%autosetup -p1
tar -xzf %{SOURCE1} -C ffi/webgpu-headers --strip-components=1

%build
export CARGO_HOME=$PWD/cargo
# What a debugger reads is hundreds of MB, and is taken out of the program anyway.
RUSTFLAGS=${RUSTFLAGS/-Cdebuginfo=2/}
features='--locked --no-default-features --features wgsl,vulkan'
cargo build --release $features
# The authors of what is linked in, with their licenses.
cargo tree --prefix none --edges normal --target x86_64-unknown-linux-gnu $features --format '{p}' |
  sed -n 's/^\([^ ]*\) v\([^ ]*\).*/\1-\2/p' | sort -u | while read -r crate; do
    for text in "$CARGO_HOME"/registry/src/*/"$crate"/{LICENSE,LICENCE,COPYING,UNLICENSE}*; do
      if [ -f "$text" ]; then printf '\n%%s, %%s\n\n' "$crate" "$(basename "$text")"; cat "$text"; fi
    done
  done >LICENSE.libraries

%install
install -Dp -m 644 target/release/libwgpu_native.a -t %{buildroot}%{_libdir}
install -Dp -m 644 ffi/wgpu.h ffi/webgpu-headers/webgpu.h -t %{buildroot}%{_includedir}/webgpu

%files static
%license LICENSE.libraries
%{_libdir}/libwgpu_native.a
%{_includedir}/webgpu/
