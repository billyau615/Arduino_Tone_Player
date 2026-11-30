#!/bin/bash
set -e
folder="$(cd "$(dirname "$0")" && pwd)"
exec "$folder/MacInstrument" --piano-only "$@"
