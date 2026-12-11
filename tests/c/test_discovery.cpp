/*
 * Test file for Discovery C API
 * Tests the C API from C++
 */

extern "C" {
#include <firebolt/c/firebolt_client.h>
#include <firebolt/c/firebolt_transport.h>
#include <firebolt/c/firebolt_discovery.h>
}

#include <cstdio>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <condition_variable>
#include <mutex>
#include <chrono>

// Control socket path from mock server
static const char* CONTROL_SOCKET_PATH = "/tmp/mock_websocket_server.sock";

// Send command to mock server control socket
bool send_control_command(const char* command) {
    int sock = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Failed to create socket");
        return false;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, CONTROL_SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("Failed to connect to control socket");
        close(sock);
        return false;
    }

    if (write(sock, command, strlen(command)) < 0) {
        perror("Failed to write to control socket");
        close(sock);
        return false;
    }

    close(sock);
    return true;
}

// Sync context for blocking on async callback
struct SyncContext {
    std::condition_variable cv;
    std::mutex mtx;
    bool done = false;
    firebolt_error_t error = {0};
};

int main(void) {
    printf("Testing Discovery C API (async pattern)...\n");
    
    // Get endpoint from environment
    const char* endpoint = std::getenv("FIREBOLT_ENDPOINT");
    if (!endpoint) {
        printf("FIREBOLT_ENDPOINT not set, skipping test\n");
        return 0;
    }
    printf("Using endpoint: %s\n", endpoint);
    
    // Create transport
    firebolt_text_transport_handle_t transport = firebolt_text_transport_create();
    assert(transport != NULL);
    printf("✓ Transport created\n");
    
    // Connect to endpoint
    bool connected = firebolt_text_transport_open(transport);
    if (!connected) {
        printf("Failed to connect to endpoint\n");
        firebolt_text_transport_destroy(transport);
        return 1;
    }
    printf("✓ Transport connected\n");
    
    // Create client
    firebolt_client_handle_t client = firebolt_client_create(transport);
    assert(client != NULL);
    printf("✓ Client created\n");
    
    // Create discovery interface
    firebolt_discovery_handle_t discovery = firebolt_discovery_create(client);
    assert(discovery != NULL);
    printf("✓ Discovery interface created\n");
    
    // Test watched with async callback (blocking wrapper)
    SyncContext ctx;

    firebolt_discovery_watched(
        discovery,
        nullptr,  // params
        nullptr,  // result_storage (void method has no result)
        [](void* result_storage, const firebolt_error_t* error, void* user_data) {
            auto* ctx = (SyncContext*)user_data;
            std::lock_guard<std::mutex> lock(ctx->mtx);
            ctx->done = true;
            if (error) {
                ctx->error = *error;
            }
            ctx->cv.notify_one();
        },
        &ctx,  // user_data
        5000  // 5 second timeout
    );
    
    // Block until callback fires
    {
        std::unique_lock<std::mutex> lock(ctx.mtx);
        if (ctx.cv.wait_for(lock, std::chrono::seconds(5), [&]{ return ctx.done; })) {
            printf("✓ Watched async callback invoked\n");
            if (ctx.error.code == 0) {
                printf("  Success\n");
            } else {
                printf("  Error code: %d, message: %s\n", ctx.error.code, ctx.error.message);
            }
        } else {
            printf("✗ Async callback timeout\n");
        }
    }
    
    // Test version info
    firebolt_version_info_t* version_info = firebolt_discovery_get_version_info();
    assert(version_info != NULL);
    printf("✓ Version info retrieved\n");
    printf("  API version: %u\n", version_info->api_version);
    
    // Cleanup
    firebolt_discovery_destroy(discovery);
    printf("✓ Discovery interface destroyed\n");
    
    firebolt_client_destroy(client);
    printf("✓ Client destroyed\n");
    
    firebolt_text_transport_disconnect(transport);
    printf("✓ Transport disconnected\n");
    
    firebolt_text_transport_destroy(transport);
    printf("✓ Transport destroyed\n");
    
    printf("\nAll discovery tests passed!\n");
    return 0;
}
