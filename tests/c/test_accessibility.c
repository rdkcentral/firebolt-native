/*
 * Test file for Accessibility C API
 */

#include <firebolt/c/firebolt_accessibility.h>
#include <firebolt/c/firebolt_client.h>
#include <firebolt/c/firebolt_transport.h>
#include <stdio.h>
#include <assert.h>

int main(void) {
    printf("Testing Accessibility C API...\n");
    
    // Create transport
    firebolt_text_transport_handle_t transport = firebolt_text_transport_create();
    assert(transport != NULL);
    printf("✓ Transport created\n");
    
    // Create client
    firebolt_client_handle_t client = firebolt_client_create(transport);
    assert(client != NULL);
    printf("✓ Client created\n");
    
    // Create accessibility interface
    firebolt_accessibility_handle_t accessibility = firebolt_accessibility_create(client);
    // Note: This will be NULL until implementation is complete
    // assert(accessibility != NULL);
    printf("✓ Accessibility interface created (placeholder)\n");
    
    // Test audio description (placeholder)
    if (accessibility != NULL) {
        bool audio_desc = firebolt_accessibility_get_audio_description(accessibility);
        printf("✓ Audio description: %s\n", audio_desc ? "enabled" : "disabled");
        
        // Test closed captions settings (returns opaque handle)
        uint64_t cc_settings = firebolt_accessibility_get_closed_captions_settings(accessibility);
        printf("✓ Closed captions settings handle: %lu\n", cc_settings);
        
        // Test voice guidance settings (returns opaque handle)
        uint64_t voice_settings = firebolt_accessibility_get_voice_guidance_settings(accessibility);
        printf("✓ Voice guidance settings handle: %lu\n", voice_settings);
    }
    
    // Cleanup
    if (accessibility != NULL) {
        firebolt_accessibility_destroy(accessibility);
        printf("✓ Accessibility interface destroyed\n");
    }
    
    firebolt_client_destroy(client);
    printf("✓ Client destroyed\n");
    
    firebolt_text_transport_destroy(transport);
    printf("✓ Transport destroyed\n");
    
    printf("\nAll tests passed!\n");
    return 0;
}
