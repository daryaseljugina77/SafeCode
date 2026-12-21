FROM ubuntu:24.04 AS build
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential cmake qt6-base-dev libssl-dev ca-certificates \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . .
RUN cmake -S . -B /build -DCMAKE_BUILD_TYPE=Release && cmake --build /build -j2

FROM ubuntu:24.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    libqt6widgets6 libqt6gui6 libqt6core6t64 libssl3t64 \
    libxkbcommon-x11-0 libxcb-cursor0 libgl1 ca-certificates \
    && rm -rf /var/lib/apt/lists/*
COPY --from=build /build/safecode /usr/local/bin/safecode
RUN useradd -m student
USER student
ENV QT_QPA_PLATFORM=xcb
ENTRYPOINT ["/usr/local/bin/safecode"]
