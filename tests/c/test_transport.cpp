/*
 * Test file for Transport C API
 * Tests the C API from C++
 */

extern "C" {
#include <firebolt/c/firebolt_transport.h>
}

#include <cstdio>
#include <cassert>

int main(void) {
    printf("Testing Transport C API...\n");
    
    // Create text transport
    firebolt_text_transport_handle_t transport = firebolt_text_transport_create();
    assert(transport != NULL);
    printf("✓ Text transport created\n");
    
    // Test connection status (should be false before open)
    bool connected = firebolt_text_transport_is_connected(transport);
    assert(connected == false);
    printf("✓ Transport not connected initially\n");
    
    // Test send before open (should fail)
    bool send_result = firebolt_text_transport_send(transport, "test message");
    assert(send_result == false);
    printf("✓ Send fails when not connected\n");
    
    // Cleanup
    firebolt_text_transport_destroy(transport);
    printf("✓ Transport destroyed\n");
    
    printf("\nAll transport tests passed!\n");
    return 0;
}
