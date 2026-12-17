#!/bin/bash
# Helper script to build and test firebolt-native with Docker

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# Color output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

print_usage() {
    echo "Usage: $0 <command> [options]"
    echo ""
    echo "Commands:"
    echo "  build-ws          Build websocket transport implementation"
    echo "  test-ws           Test websocket transport implementation"
    echo "  build-eyil        Build eyil protocol implementation (requires eyil-secure-gateway)"
    echo "  test-eyil         Test eyil protocol implementation (requires build-eyil first)"
    echo "  test-with-mock    Build and run all tests with mock WebSocket server"
    echo "  shell             Open interactive shell in container"
    echo "  help              Show this help message"
    echo ""
    echo "Examples:"
    echo "  $0 build-ws"
    echo "  $0 test-ws"
    echo "  $0 build-eyil"
    echo "  $0 test-eyil"
    echo "  $0 test-with-mock"
    echo "  $0 shell"
}

build_websocket() {
    echo -e "${GREEN}Building websocket transport implementation...${NC}"
    docker build -t firebolt-native-ws .
    docker run --rm \
        -v "$(pwd)":/workspace \
        firebolt-native-ws \
        bash -c "cd /workspace && mkdir -p build && cd build && cmake .. -DBUILD_TESTING=ON && make"
    echo -e "${GREEN}Build complete!${NC}"
}

test_websocket() {
    echo -e "${GREEN}Running websocket transport tests...${NC}"
    if [ ! -d "build" ]; then
        echo -e "${YELLOW}Build directory not found. Building first...${NC}"
        build_websocket
    fi
    docker run --rm \
        -v "$(pwd)":/workspace \
        firebolt-native-ws \
        bash -c "cd /workspace/build && ./transports/websocket/test_websocket_transport"
}

build_eyil() {
    echo -e "${GREEN}Building eyil protocol implementation...${NC}"
    if [ ! -d "../eyil-secure-gateway" ]; then
        echo -e "${RED}Error: eyil-secure-gateway not found at ../eyil-secure-gateway${NC}"
        echo "Please clone eyil-secure-gateway to the parent directory or set EYIL_GATEWAY_DIR"
        exit 1
    fi

    docker build -t firebolt-native-eyil .
    docker run --rm \
        -v "$(pwd)":/workspace/firebolt-native \
        -v "$(pwd)/../eyil-secure-gateway":/workspace/eyil-secure-gateway \
        -v "$(pwd)/build-eyil":/workspace/build \
        -e EYIL_GATEWAY_DIR=/workspace/eyil-secure-gateway \
        firebolt-native-eyil \
        /workspace/firebolt-native/build-docker.sh
    echo -e "${GREEN}Build complete!${NC}"
}

test_eyil() {
    echo -e "${GREEN}Running eyil protocol tests...${NC}"
    if [ ! -d "build-eyil/firebolt-native" ]; then
        echo -e "${RED}Error: Build directory not found. Run 'build-eyil' first.${NC}"
        exit 1
    fi

    docker run --rm \
        -v "$(pwd)":/workspace/firebolt-native \
        -v "$(pwd)/build-eyil":/workspace/build \
        firebolt-native-eyil \
        bash -c "cd /workspace/build/firebolt-native && LD_LIBRARY_PATH=/workspace/build/eyil-gateway ctest --output-on-failure"
    echo -e "${GREEN}Tests complete!${NC}"
}

open_shell() {
    echo -e "${GREEN}Opening interactive shell...${NC}"
    docker build -t firebolt-native-shell . > /dev/null 2>&1 || true
    docker run --rm -it \
        -v "$(pwd)":/workspace \
        firebolt-native-shell \
        bash
}

test_with_mock() {
    echo -e "${GREEN}Building and running tests with mock WebSocket server...${NC}"
    docker build -t firebolt-native-ws .
    docker run --rm \
        -v "$(pwd)":/workspace \
        -v "$(pwd)/build":/workspace/build \
        firebolt-native-ws \
        bash -c "cd /workspace && mkdir -p build && cd build && cmake .. -DBUILD_TESTING=ON && make && ../scripts/run-tests-with-mock-server.sh"
    echo -e "${GREEN}Tests complete!${NC}"
}

# Parse command
case "${1:-help}" in
    build-ws)
        build_websocket
        ;;
    test-ws)
        test_websocket
        ;;
    build-eyil)
        build_eyil
        ;;
    test-eyil)
        test_eyil
        ;;
    test-with-mock)
        test_with_mock
        ;;
    shell)
        open_shell
        ;;
    help|*)
        print_usage
        ;;
esac
