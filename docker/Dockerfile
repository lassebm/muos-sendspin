# Build environment for the muOS device build (aarch64), and its lint. Debian trixie: GCC 14 for
# C++23, and glibc 2.41, which must not exceed the device's 2.44 (a binary needs a glibc at least as
# new as the one it was built against). Runs natively on arm64 hosts: no cross toolchain.
#
#   docker build --platform linux/arm64 -t muos-sendspin-build docker/
FROM --platform=linux/arm64 debian:trixie-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build git ca-certificates curl pkg-config pipx shellcheck \
    && rm -rf /var/lib/apt/lists/*

# SDL 3.4.22, matching the device's /usr/lib/libSDL3.so.0.4.22 (same SONAME and API; muOS's patches
# change behaviour). We compile and link against it but never ship it: at runtime the binary loads
# the device's own patched copy. So it needs no working video or audio driver here.
ARG SDL_VERSION=3.4.22
RUN curl -fsSL "https://github.com/libsdl-org/SDL/releases/download/release-${SDL_VERSION}/SDL3-${SDL_VERSION}.tar.gz" \
        | tar -xz -C /tmp \
    && cmake -S /tmp/SDL3-${SDL_VERSION} -B /tmp/sdl-build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/opt/sdl3 -DCMAKE_INSTALL_LIBDIR=lib \
        -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_UNIX_CONSOLE_BUILD=ON \
    && cmake --build /tmp/sdl-build && cmake --install /tmp/sdl-build \
    && rm -rf /tmp/SDL3-${SDL_VERSION} /tmp/sdl-build

# The lint's clang tools, pinned: their output changes between versions. Bump both together. After
# SDL, so a bump doesn't rebuild it.
RUN PIPX_HOME=/opt/pipx PIPX_BIN_DIR=/usr/local/bin pipx install clang-format==23.1.3 \
    && PIPX_HOME=/opt/pipx PIPX_BIN_DIR=/usr/local/bin pipx install clang-tidy==23.1.4

WORKDIR /src
