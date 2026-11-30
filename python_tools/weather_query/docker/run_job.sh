#!/bin/sh
. /app/cron.env
cd /app
exec /app/.venv/bin/python main.py
