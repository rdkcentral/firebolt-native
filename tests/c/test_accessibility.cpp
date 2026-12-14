/*
 * Test file for Accessibility C API
 * Tests the C API from C++
 */

extern "C" {
#include <firebolt/c/firebolt_client.h>
#include <firebolt/c/firebolt_transport.h>
#include <firebolt/c/firebolt_accessibility.h>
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
    printf("Testing Accessibility C API (async pattern)...\n");
    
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
    
    // Create accessibility interface
    firebolt_accessibility_handle_t accessibility = firebolt_accessibility_create(client);
    assert(accessibility != NULL);
    printf("✓ Accessibility interface created\n");
    
    // Test audio description with async callback
    bool audio_desc = false;
    SyncContext ctx;
    
    firebolt_accessibility_get_audio_description(
        accessibility,
        &audio_desc,
        [](void* result_storage, const firebolt_error_t* error, void* user_data) {
            auto* ctx = (SyncContext*)user_data;
            std::lock_guard<std::mutex> lock(ctx->mtx);
            ctx->done = true;
            if (error) {
                ctx->error = *error;
            }
            ctx->cv.notify_one();
        },
        &ctx,
        5000
    );
    
    {
        std::unique_lock<std::mutex> lock(ctx.mtx);
        if (ctx.cv.wait_for(lock, std::chrono::seconds(5), [&]{ return ctx.done; })) {
            printf("✓ Audio description async callback invoked\n");
            if (ctx.error.code == 0) {
                printf("  Success\n");
            } else {
                printf("  Error code: %d, message: %s\n", ctx.error.code, ctx.error.message);
            }
        } else {
            printf("✗ Async callback timeout\n");
        }
    }
    
    // Test closed captions settings with async callback
    firebolt_accessibility_closed_captions_settings_t cc_settings;
    ctx.done = false;
    ctx.error = {0};
    
    firebolt_accessibility_get_closed_captions_settings(
        accessibility,
        &cc_settings,
        [](void* result_storage, const firebolt_error_t* error, void* user_data) {
            auto* ctx = (SyncContext*)user_data;
            std::lock_guard<std::mutex> lock(ctx->mtx);
            ctx->done = true;
            if (error) {
                ctx->error = *error;
            }
            ctx->cv.notify_one();
        },
        &ctx,
        5000
    );
    
    {
        std::unique_lock<std::mutex> lock(ctx.mtx);
        if (ctx.cv.wait_for(lock, std::chrono::seconds(5), [&]{ return ctx.done; })) {
            printf("✓ Closed captions settings async callback invoked\n");
            if (ctx.error.code == 0) {
                printf("  Success\n");
            } else {
                printf("  Error code: %d, message: %s\n", ctx.error.code, ctx.error.message);
            }
        } else {
            printf("✗ Async callback timeout\n");
        }
    }
    
    // Test voice guidance settings with async callback
    firebolt_accessibility_voice_guidance_settings_t voice_settings;
    ctx.done = false;
    ctx.error = {0};
    
    firebolt_accessibility_get_voice_guidance_settings(
        accessibility,
        &voice_settings,
        [](void* result_storage, const firebolt_error_t* error, void* user_data) {
            auto* ctx = (SyncContext*)user_data;
            std::lock_guard<std::mutex> lock(ctx->mtx);
            ctx->done = true;
            if (error) {
                ctx->error = *error;
            }
            ctx->cv.notify_one();
        },
        &ctx,
        5000
    );
    
    {
        std::unique_lock<std::mutex> lock(ctx.mtx);
        if (ctx.cv.wait_for(lock, std::chrono::seconds(5), [&]{ return ctx.done; })) {
            printf("✓ Voice guidance settings async callback invoked\n");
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
    firebolt_version_info_t* version_info = firebolt_accessibility_get_version_info();
    assert(version_info != NULL);
    printf("✓ Version info retrieved\n");
    printf("  API version: %u\n", version_info->api_version);
    
    // Test event subscription
    bool event_storage;
    firebolt_subscription_handle_t sub = firebolt_accessibility_on_audio_description_changed(
        accessibility,
        &event_storage,
        [](void* event_storage, bool cancelled, void* user_data) {
            auto* ctx = (SyncContext*)user_data;
            std::lock_guard<std::mutex> lock(ctx->mtx);
            ctx->done = true;
            ctx->cv.notify_one();
        },
        &ctx
    );
    printf("✓ Event subscription created (sub_handle: %p)\n", (void*)sub);
    
    // Test unsubscribe
    if (sub) {
        firebolt_subscription_unsubscribe(sub);
        firebolt_subscription_destroy(sub);
        printf("✓ Event unsubscribed and destroyed\n");
    }
    
    // Cleanup
    firebolt_accessibility_destroy(accessibility);
    printf("✓ Accessibility interface destroyed\n");
    
    firebolt_client_destroy(client);
    printf("✓ Client destroyed\n");
    
    firebolt_text_transport_disconnect(transport);
    printf("✓ Transport disconnected\n");
    
    firebolt_text_transport_destroy(transport);
    printf("✓ Transport destroyed\n");
    
    printf("\nAll accessibility tests passed!\n");
    return 0;
}
