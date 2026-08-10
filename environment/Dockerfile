# ============================================================
# BUILD STAGE
# ============================================================

FROM public.ecr.aws/docker/library/python:3.13-slim-bookworm AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       gcc \
       libc6-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build

COPY src/ /build/src/

RUN gcc -O2 -s -o /build/metal_inspector \
    /build/src/metal_inspector.c \
    /build/src/metal_detector.c \
    /build/src/surface_sim.c \
    /build/src/keymac.c \
    -lm


# ============================================================
# RUNTIME STAGE
# ============================================================

FROM public.ecr.aws/docker/library/python:3.13-slim-bookworm

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       tmux \
       asciinema \
    && rm -rf /var/lib/apt/lists/*

# Runtime Python dependencies
COPY requirements.lock /tmp/requirements.lock

RUN python -m pip install \
    --no-cache-dir \
    --require-hashes \
    --no-deps \
    -r /tmp/requirements.lock \
    && rm -f /tmp/requirements.lock

# Offline verifier wheels
RUN mkdir -p /opt/verifier-wheels \
    && python -m pip download \
       --no-cache-dir \
       -d /opt/verifier-wheels \
       pytest==8.4.1 \
       pytest-json-ctrf==0.3.5

# Sealed simulator
COPY --from=build /build/metal_inspector /app/metal_inspector

# Runtime directories
RUN mkdir -p /var/lib/metal-inspector \
    && chmod 777 /var/lib/metal-inspector \
    && mkdir -p /app/results

WORKDIR /app