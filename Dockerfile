FROM ubuntu:26.04 AS build

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential ca-certificates cmake libcurl4-openssl-dev \
    libpq-dev nlohmann-json3-dev pkg-config \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt main.cpp database_config.h ./
COPY test/config_test.cpp test/config_test.cpp
ARG BUILD_JOBS=2
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_SHARED_LIBS=OFF -DCMAKE_COMPILE_WARNING_AS_ERROR=ON \
    && cmake --build build --parallel "$BUILD_JOBS" \
    && ctest --test-dir build --output-on-failure

FROM ubuntu:26.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates libcurl4t64 libpq5 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=build /src/build/main ./main
COPY config.json ./config.json
USER 65532:65532
ENTRYPOINT ["/app/main"]
