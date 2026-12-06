# Build env for the Telink tc32 toolchain (x86 Linux only; runs emulated on Apple Silicon).
FROM --platform=linux/amd64 debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends make python3 curl ca-certificates bzip2 \
 && curl -fsSL http://shyboy.oss-cn-shenzhen.aliyuncs.com/readonly/tc32_gcc_v2.0.tar.bz2 | tar -xj -C /opt \
 && apt-get purge -y curl bzip2 && rm -rf /var/lib/apt/lists/*
ENV PATH=/opt/tc32/bin:$PATH
WORKDIR /src
