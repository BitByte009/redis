#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

# Build both programs and run the command checks on an isolated server.
# The tests never use the existing database on port 6379.
make -s test
