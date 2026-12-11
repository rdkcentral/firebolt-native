/*
 * Test file for Localization C API
 * Tests the C API from C++
 */

extern "C" {
#include <firebolt/c/firebolt_client.h>
#include <firebolt/c/firebolt_transport.h>
#include <firebolt/c/firebolt_localization.h>
}

#include <cstdio>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <condition_variable>
#include <mutex>
#include <chrono>

// Sync context for blocking on async callback
struct SyncContext {
    std::condition_variable cv;
    std::mutex mtx;
    bool done = false;
    firebolt_error_t error = {0};
};

int main(void) {
    printf("Testing Localization C API (async pattern)...\n");
    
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
    
    // Create localization interface
    firebolt_localization_handle_t localization = firebolt_localization_create(client);
    assert(localization != NULL);
    printf("✓ Localization interface created\n");
    
    // TODO: Add method tests with async callback pattern
    // Example:
    // bool result;
    // SyncContext ctx;
    // (
    //     localization,
    //     &result,
    //     [](void* result_storage, const firebolt_error_t* error, void* user_data) {
    //         auto* ctx = (SyncContext*)user_data;
    //         std::lock_guard<std::mutex> lock(ctx->mtx);
    //         ctx->done = true;
    //         if (error) {
    //             ctx->error = *error;
    //         }
    //         ctx->cv.notify_one();
    //     },
    //     &ctx,
    //     5000
    // );
    
    // Test version info
    firebolt_version_info_t* version_info = firebolt_localization_get_version_info();
    assert(version_info != NULL);
    printf("✓ Version info retrieved\n");
    printf("  API version: %u\n", version_info->api_version);
    
    // Cleanup
    firebolt_localization_destroy(localization);
    printf("✓ Localization interface destroyed\n");
    
    firebolt_client_destroy(client);
    printf("✓ Client destroyed\n");
    
    firebolt_text_transport_disconnect(transport);
    printf("✓ Transport disconnected\n");
    
    firebolt_text_transport_destroy(transport);
    printf("✓ Transport destroyed\n");
    
    printf("\nAll localization tests passed!\n");
    return 0;
}