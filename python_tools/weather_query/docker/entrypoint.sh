#!/bin/sh
set -e

# supercronic passes the container's environment to jobs, so no cron.env needed.

# Run once at startup.
/app/docker/run_job.sh || echo "startup run failed; supercronic will retry on schedule"

exec supercronic /app/docker/crontab
