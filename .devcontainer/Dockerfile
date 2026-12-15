FROM ubuntu:resolute AS llvm-keyring
RUN --mount=type=cache,target=/var/cache/apt,sharing=locked \
    --mount=type=cache,target=/var/lib/apt/lists,sharing=locked \
    apt-get update && apt-get install -y --no-install-recommends ca-certificates curl gnupg \
    && curl -fsSL https://apt.llvm.org/llvm-snapshot.gpg.key | gpg --dearmor -o /llvm.gpg

FROM ubuntu:resolute

ENV DEBIAN_FRONTEND=noninteractive
ARG LLVM_VERSION=23

RUN echo 'path-exclude /usr/share/doc/*' > /etc/dpkg/dpkg.cfg.d/01-no-doc \
    && echo 'path-exclude /usr/share/man/*' >> /etc/dpkg/dpkg.cfg.d/01-no-doc \
    && rm -f /etc/apt/apt.conf.d/docker-clean \
    && echo 'Binary::apt::APT::Keep-Downloaded-Packages "true";' > /etc/apt/apt.conf.d/keep-cache

RUN --mount=type=cache,target=/var/cache/apt,sharing=locked \
    --mount=type=cache,target=/var/lib/apt/lists,sharing=locked \
    apt-get update && apt-get install -y --no-install-recommends \
    software-properties-common \
    ca-certificates \
    curl \
    git \
    ninja-build \
    cmake \
    socat

RUN add-apt-repository -y ppa:ubuntu-toolchain-r/test && \
    apt-get update && \
    apt-get install -y gcc-16 g++-16

COPY --from=llvm-keyring /llvm.gpg /usr/share/keyrings/llvm.gpg
RUN --mount=type=cache,target=/var/cache/apt,sharing=locked \
    --mount=type=cache,target=/var/lib/apt/lists,sharing=locked \
    echo "deb [signed-by=/usr/share/keyrings/llvm.gpg] https://apt.llvm.org/resolute/ llvm-toolchain-resolute-${LLVM_VERSION} main" > /etc/apt/sources.list.d/llvm.list \
    && apt-get update && apt-get install -y --no-install-recommends \
    clang-${LLVM_VERSION} \
    lld-${LLVM_VERSION} \
    llvm-${LLVM_VERSION} \
    libc++-${LLVM_VERSION}-dev \
    libc++abi-${LLVM_VERSION}-dev \
    libclang-rt-${LLVM_VERSION}-dev \
    clang-tidy-${LLVM_VERSION} \
    clangd-${LLVM_VERSION} \
    clang-format-${LLVM_VERSION}

RUN ARCH=$(uname -m) && \
    curl -fsSLo /tmp/cmake.sh https://github.com/Kitware/CMake/releases/download/v4.5.1/cmake-4.5.1-linux-${ARCH}.sh && \
    sh /tmp/cmake.sh --prefix=/usr/local --skip-license && \
    rm /tmp/cmake.sh && \
    cmake --version