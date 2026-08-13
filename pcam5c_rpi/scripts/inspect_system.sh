#!/usr/bin/env bash
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
mkdir -p "$ROOT/logs"
exec > >(tee "$ROOT/logs/inspect_system_$(date +%Y%m%d_%H%M%S).log") 2>&1
cat /etc/os-release
uname -a
cat /proc/device-tree/model 2>/dev/null; echo
vcgencmd version 2>/dev/null || true
