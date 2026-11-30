#!/usr/bin/env bash
# Runs integration tests with a mock WebSocket server
#
# Usage: scripts/run-tests-with-mock-server.sh [build-dir] [port]
#   build-dir  CMake build directory (default: build)
#   port       WebSocket server port (default: 8765)

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

BUILD_DIR="${REPO_ROOT}/${1:-build}"
PORT="${2:-8765}"
MOCK_SERVER_PID=""

# Cleanup function
cleanup() {
    echo "==> Cleaning up..."
    if [ -n "${MOCK_SERVER_PID}" ]; then
        echo "Stopping mock WebSocket server (PID: ${MOCK_SERVER_PID})"
        kill "${MOCK_SERVER_PID}" 2>/dev/null || true
        wait "${MOCK_SERVER_PID}" 2>/dev/null || true
    fi
}

# Trap signals for cleanup
trap cleanup EXIT INT TERM

echo "==> Starting mock WebSocket server on port ${PORT}"
"${BUILD_DIR}/mock_websocket_server" "server" "${PORT}" &
MOCK_SERVER_PID=$!

# Wait for server to start
echo "Waiting for server to start..."
sleep 2

# Check if server is running
if ! kill -0 "${MOCK_SERVER_PID}" 2>/dev/null; then
    echo "Error: Mock server failed to start"
    exit 1
fi

echo "Mock WebSocket server started (PID: ${MOCK_SERVER_PID})"

echo "==> Running tests with WebSocket server"
cd "${BUILD_DIR}"
ctest --output-on-failure

echo "==> Tests completed"
