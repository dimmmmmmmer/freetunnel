ARG UBUNTU_VERSION=24.04
FROM ubuntu:${UBUNTU_VERSION}
# CI supplies its public CA bundle so the minimal image can bootstrap apt
# over HTTPS. Local builds without a bundle use the image's configured mirrors.
# hadolint ignore=DL3008
RUN --mount=type=secret,id=ubuntu_roots \
    set -eu; \
    if [ -f /run/secrets/ubuntu_roots ]; then \
        install -D -m 0644 /run/secrets/ubuntu_roots /etc/ssl/certs/ca-certificates.crt; \
        for source in /etc/apt/sources.list /etc/apt/sources.list.d/ubuntu.sources; do \
            if [ -f "$source" ]; then \
                sed -i -E 's#http://(archive|security)\.ubuntu\.com/ubuntu#https://\1.ubuntu.com/ubuntu#g' "$source"; \
            fi; \
        done; \
    fi; \
    apt-get -o APT::Update::Error-Mode=any -o Acquire::Retries=3 update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    cmake g++ ninja-build libssl-dev openssl python3 sudo iproute2 \
    libgl-dev libglx-dev libopengl-dev libegl-dev libxkbcommon0 libfontconfig1 libglib2.0-0 \
    libdbus-1-3 libxcb1 libx11-6 libx11-xcb1 libpcre2-16-0 libicu-dev \
    && rm -rf /var/lib/apt/lists/*
