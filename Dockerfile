# Build and run pf-server.
#
#   docker build -t pf-server .
#   docker run --rm -p 8080:8080 -v /path/to/models:/models \
#       pf-server --model /models/privacy-filter-nemotron-q8.gguf
#
# Model weights are NOT baked into the image (not checked into this repo,
# see model-cards/) -- mount them at runtime instead.
ARG UBUNTU=24.04

FROM ubuntu:${UBUNTU} AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake git ca-certificates \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . .
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DPF_BUILD_TESTS=OFF -DPF_BUILD_TOOLS=OFF \
    && cmake --build build -j"$(nproc)" --target pf-server

FROM ubuntu:${UBUNTU}
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && rm -rf /var/lib/apt/lists/* \
    && useradd -r -U -m pf
COPY --from=build /src/build/server/pf-server /usr/local/bin/pf-server
USER pf
EXPOSE 8080
ENTRYPOINT ["pf-server"]
