# Build env for the Telink tc32 toolchain (x86 Linux only; runs emulated on Apple Silicon).
FROM --platform=linux/amd64 debian:bookworm-slim
ARG TC32_URL=https://shyboy.oss-cn-shenzhen.aliyuncs.com/readonly/tc32_gcc_v2.0.tar.bz2
# Upload dated 2019-01-17; the build fails if the archive ever changes.
ARG TC32_SHA256=33b854be3e3db3dba4b4dacdda2cd4ea1c94dfd4d562864a095956de7991b430
RUN apt-get update && apt-get install -y --no-install-recommends make python3 curl ca-certificates bzip2 \
 && curl -fsSL -o /tmp/tc32.tar.bz2 "$TC32_URL" \
 && echo "$TC32_SHA256  /tmp/tc32.tar.bz2" | sha256sum -c - \
 && tar -xjf /tmp/tc32.tar.bz2 -C /opt && rm /tmp/tc32.tar.bz2 \
 && apt-get purge -y curl bzip2 && rm -rf /var/lib/apt/lists/*
ENV PATH=/opt/tc32/bin:$PATH
WORKDIR /src
