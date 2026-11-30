# syntax=docker/dockerfile:1
FROM ghcr.io/astral-sh/uv:python3.13-bookworm-slim

ARG TZ=America/New_York
ENV TZ=${TZ} \
  PYTHONUNBUFFERED=1 \
  UV_COMPILE_BYTECODE=1 \
  UV_LINK_MODE=copy \
  UV_PYTHON_DOWNLOADS=never

RUN apt-get update \
  && apt-get install -y --no-install-recommends cron tzdata curl ca-certificates \
  && ln -snf /usr/share/zoneinfo/$TZ /etc/localtime && echo "$TZ" > /etc/timezone \
  && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY pyproject.toml uv.lock .python-version ./
RUN --mount=type=cache,target=/root/.cache/uv \
  uv sync --locked --no-dev --no-install-project

COPY main.py ./
COPY docker/ ./docker/
RUN sed -i 's/\r$//' docker/* \
  && chmod +x docker/*.sh docker/*.fish \
  && mkdir -p /etc/fish/functions \
  && cp docker/notify-email.fish /etc/fish/functions/ \
  && crontab docker/crontab

VOLUME ["/data"]
ENTRYPOINT ["/app/docker/entrypoint.sh"]
