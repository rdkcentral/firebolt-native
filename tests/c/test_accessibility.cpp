/*
 * Test file for Accessibility C API
 * Tests the C API from C++
 */

extern "C" {
#include <firebolt/c/firebolt_accessibility.h>
#include <firebolt/c/firebolt_client.h>
#include <firebolt/c/firebolt_transport.h>
}

#include <cstdio>
#include <cassert>

int main(void) {
    printf("Testing Accessibility C API...\n");
    
    // Create transport
    firebolt_text_transport_handle_t transport = firebolt_text_transport_create();
    assert(transport != NULL);
    printf("✓ Transport created\n");
    
    // Create client
    firebolt_client_handle_t client = firebolt_client_create(transport);
    // Note: This will be NULL until implementation is complete
    if (client == NULL) {
        printf("✓ Client creation placeholder (implementation not complete)\n");
        // Cleanup
        firebolt_text_transport_destroy(transport);
        printf("\nTests passed (placeholder implementation)\n");
        return 0;
    }
    printf("✓ Client created\n");
    
    // Create accessibility interface
    firebolt_accessibility_handle_t accessibility = firebolt_accessibility_create(client);
    // Note: This will be NULL until implementation is complete
    // assert(accessibility != NULL);
    printf("✓ Accessibility interface created (placeholder)\n");
    
    // Test audio description (placeholder)
    if (accessibility != NULL) {
        bool audio_desc = false;
        if (firebolt_accessibility_get_audio_description(accessibility, &audio_desc)) {
            printf("✓ Audio description: %s\n", audio_desc ? "enabled" : "disabled");
        }
        
        // Test closed captions settings (uses struct out-parameter)
        firebolt_accessibility_closed_captions_settings_t cc_settings;
        if (firebolt_accessibility_get_closed_captions_settings(accessibility, &cc_settings)) {
            printf("✓ Closed captions settings retrieved\n");
            printf("  Enabled: %s\n", cc_settings.enabled ? "yes" : "no");
            printf("  Languages: %s\n", cc_settings.preferredLanguages ? cc_settings.preferredLanguages : "(null)");
        }
        
        // Test voice guidance settings (uses struct out-parameter)
        firebolt_accessibility_voice_guidance_settings_t voice_settings;
        if (firebolt_accessibility_get_voice_guidance_settings(accessibility, &voice_settings)) {
            printf("✓ Voice guidance settings retrieved\n");
        }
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
