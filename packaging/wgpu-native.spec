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
Source2:        wgpu-native.crates.patch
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
# wgpu-core keeps each kernel as it read it for as long as the kernel can run, and nothing looks at it again. With the
# models that is 16 MB. nix/native.nix does it too. If one day it has another name, sed gets no files and this fails.
cargo fetch --locked
grep -l ' _shader_module: ' "$CARGO_HOME"/registry/src/*/wgpu-core-*/src/{pipeline,device/resource}.rs |
  xargs sed -i '/ _shader_module: /d'
patch -d "$CARGO_HOME"/registry/src/* -p1 <%{SOURCE2}
# In place of those of the system, that say how to optimise it: that is in the patch. As in nix/native.nix.
export RUSTFLAGS=-Cforce-unwind-tables=no
cargo build --release --locked
# The authors of what is linked in, with their licenses.
cargo tree --prefix none --edges normal --target x86_64-unknown-linux-gnu --locked --format '{p}' |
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
