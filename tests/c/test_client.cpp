/*
 * Test file for Client C API
 * Tests the C API from C++
 */

extern "C" {
#include <firebolt/c/firebolt_client.h>
#include <firebolt/c/firebolt_transport.h>
}

#include <cstdio>
#include <cassert>
#include <cstdlib>

int main(void) {
    printf("Testing Client C API...\n");
    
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
    
    // Note: In a real test with mock server, we would:
    // 1. Connect to the endpoint
    // 2. Wait for connection
    // 3. Use mock server to inject responses
    // For now, we just verify lifecycle
    
    // Create client
    firebolt_client_handle_t client = firebolt_client_create(transport);
    assert(client != NULL);
    printf("✓ Client created\n");
    
    // Test shutdown
    firebolt_client_shutdown(client);
    printf("✓ Client shutdown\n");
    
    // Cleanup
    firebolt_client_destroy(client);
    printf("✓ Client destroyed\n");
    
    firebolt_text_transport_destroy(transport);
    printf("✓ Transport destroyed\n");
    
    printf("\nAll client tests passed!\n");
    return 0;
}
