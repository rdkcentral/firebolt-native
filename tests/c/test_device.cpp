/*
 * Test file for Device C API
 * Tests the C API from C++
 */

extern "C" {
#include <firebolt/c/firebolt_client.h>
#include <firebolt/c/firebolt_transport.h>
}

#include <cstdio>
#include <cassert>

int main(void) {
    printf("Testing Device C API...\n");
    
    // Create transport
    firebolt_text_transport_handle_t transport = firebolt_text_transport_create();
    assert(transport != NULL);
    printf("✓ Transport created\n");
    
    // Create client
    firebolt_client_handle_t client = firebolt_client_create(transport);
    assert(client != NULL);
    printf("✓ Client created\n");
    
    // Note: Device interface testing will be added when firebolt_device.h is generated
    printf("✓ Device interface placeholder\n");
    
    // Cleanup
    firebolt_client_destroy(client);
    printf("✓ Client destroyed\n");
    
    firebolt_text_transport_destroy(transport);
    printf("✓ Transport destroyed\n");
    
    printf("\nAll tests passed!\n");
    return 0;
}
