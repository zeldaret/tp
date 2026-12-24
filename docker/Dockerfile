FROM debian:13-slim@sha256:a99cfc517144bc59b1978475ec53b46ecabec7e43635402ee5b77cc54cd1b20a

ENV DEBIAN_FRONTEND=noninteractive

# Build toolchains and dev libraries
RUN --mount=type=cache,target=/var/cache/apt \
    --mount=type=cache,target=/var/lib/apt/lists \
    rm -f /etc/apt/apt.conf.d/docker-clean \
    && apt-get update \
    && apt-get install -y --no-install-recommends \
    # Compilers
    clang \
    lld \
    libc++-dev \
    libc++abi-dev \
    xz-utils \
    # Build system
    make \
    cmake \
    ninja-build \
    pkg-config \
    # OpenGL / GPU headers
    libgl-dev \
    libglu1-mesa-dev \
    libgles-dev \
    # X11
    libx11-dev \
    libxext-dev \
    libxrandr-dev \
    libxcursor-dev \
    libxi-dev \
    libxss-dev \
    libxtst-dev \
    libxfixes-dev \
    # Wayland
    libwayland-dev \
    libxkbcommon-dev \
    wayland-protocols \
    # Audio
    libasound2-dev \
    libpulse-dev \
    libpipewire-0.3-dev \
    # Misc SDL3 deps
    libdbus-1-dev \
    libudev-dev \
    # siphon deps
    libzstd-dev \
    # augment deps
    libffi-dev \
    # Utilities
    git \
    curl \
    zip \
    ccache \
    mold \
    bison \
    flex \
    ca-certificates \
    libssl-dev \
    unzip \
    wget \
    file \
    patch \
    python3 \
    python3-yaml \
    python3-pip \
    llvm \
    nodejs

RUN pip install --break-system-packages --no-cache-dir libclang==18.1.1

RUN ARCH=$(uname -m) \
    && case "$ARCH" in \
        x86_64)  PKG=bun-linux-x64 ;; \
        aarch64) PKG=bun-linux-aarch64 ;; \
        *) echo "Unsupported host arch: $ARCH" >&2 && exit 1 ;; \
    esac \
    && curl -L -o /tmp/bun.zip \
        "https://github.com/oven-sh/bun/releases/download/bun-v1.3.14/${PKG}.zip" \
    && unzip -q /tmp/bun.zip -d /tmp \
    && mv "/tmp/${PKG}/bun" /usr/local/bin/bun \
    && chmod +x /usr/local/bin/bun \
    && rm -rf /tmp/bun.zip "/tmp/${PKG}"

RUN git config --global --add safe.directory '*'

# llvm-mingw (Clang-based MinGW cross-compiler for Windows builds)
RUN ARCH=$(uname -m) \
    && case "$ARCH" in \
        x86_64)  PKG=llvm-mingw-20260407-ucrt-ubuntu-22.04-x86_64 ;; \
        aarch64) PKG=llvm-mingw-20260407-ucrt-ubuntu-22.04-aarch64 ;; \
        *) echo "Unsupported host arch: $ARCH" >&2 && exit 1 ;; \
    esac \
    && curl -L -o /tmp/llvm-mingw.tar.xz \
        "https://github.com/mstorsjo/llvm-mingw/releases/download/20260407/${PKG}.tar.xz" \
    && tar xJf /tmp/llvm-mingw.tar.xz -C /opt \
    && ln -s "/opt/${PKG}" /opt/llvm-mingw \
    && rm /tmp/llvm-mingw.tar.xz
ENV PATH="/opt/llvm-mingw/bin:${PATH}"

# DirectXShaderCompiler (DXC)
# Linux binaries
RUN curl -L -o /tmp/dxc.tar.gz \
        https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.9.2602/linux_dxc_2026_02_20.x86_64.tar.gz \
    && mkdir -p /opt/dxc/linux \
    && tar xzf /tmp/dxc.tar.gz -C /opt/dxc/linux \
    && rm /tmp/dxc.tar.gz \
    && ln -s /opt/dxc/linux/lib/libdxcompiler.so /usr/local/lib/ \
    && ln -s /opt/dxc/linux/lib/libdxil.so /usr/local/lib/ \
    && ln -s /opt/dxc/linux/include/dxc /usr/local/include/dxc \
    && ldconfig

# Windows binaries
RUN curl -L -o /tmp/dxc_win.zip \
        https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.9.2602/dxc_2026_02_20.zip \
    && mkdir -p /opt/dxc/windows \
    && unzip -q /tmp/dxc_win.zip -d /opt/dxc/windows \
    && rm /tmp/dxc_win.zip

RUN ARCH=$(uname -m) \
    && case "$ARCH" in \
        x86_64)  PKG=apple-codesign-0.29.0-x86_64-unknown-linux-musl ;; \
        aarch64) PKG=apple-codesign-0.29.0-aarch64-unknown-linux-musl ;; \
        *) echo "Unsupported host arch: $ARCH" >&2 && exit 1 ;; \
    esac \
    && curl -L -o /tmp/rcodesign.tar.gz \
        "https://github.com/indygreg/apple-platform-rs/releases/download/apple-codesign/0.29.0/${PKG}.tar.gz" \
    && tar xzf /tmp/rcodesign.tar.gz -C /tmp \
    && mv "/tmp/${PKG}/rcodesign" /usr/local/bin/rcodesign \
    && chmod +x /usr/local/bin/rcodesign \
    && rm -rf /tmp/rcodesign.tar.gz "/tmp/${PKG}"

ENV PATH="/opt/dxc/linux/bin:${PATH}"
RUN git clone --depth 1 https://github.com/KhronosGroup/Vulkan-Headers /opt/vulkan-headers

ENV CPM_SOURCE_CACHE=/cpm-cache
WORKDIR /src