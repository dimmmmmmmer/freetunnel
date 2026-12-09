ARG UBUNTU_VERSION=24.04
FROM ubuntu:${UBUNTU_VERSION}
ARG UBUNTU_MIRROR
# CI selects the regional mirror. Keep the image's suites, components and keys.
# The runner mounts prebuilt test binaries and its Qt SDK. Only runtime libraries are needed here.
# hadolint ignore=DL3008
RUN set -eu; \
    if [ -n "${UBUNTU_MIRROR:-}" ]; then \
        sed -i -E "s|^URIs: .*|URIs: $UBUNTU_MIRROR|" /etc/apt/sources.list.d/ubuntu.sources; \
    fi; \
    apt-get -o APT::Update::Error-Mode=any -o Acquire::Retries=3 update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    openssl python3 sudo iproute2 \
    libgl1 libglx0 libopengl0 libegl1 libxkbcommon0 libfontconfig1 libglib2.0-0 \
    libdbus-1-3 libxcb1 libx11-6 libx11-xcb1 libpcre2-16-0 '?name(^libicu[0-9]+$)' \
    && rm -rf /var/lib/apt/lists/*
