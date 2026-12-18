import { defineConfig } from 'vitepress'

export default defineConfig({
  base: '/firebolt-native/api-docs/',
  title: 'Firebolt Native API Documentation',
  description: 'C++ API documentation for Firebolt 9 Native client',
  head: [
    ['link', { rel: 'icon', href: '/firebolt-native/api-docs/firebolt-logo-small.png' }]
  ],
  themeConfig: {
    nav: [
      { text: 'Home', link: '/' },
      { text: 'API Docs', link: '/api/accessibility' }
    ],
    sidebar: {
      '/api/': [
        {
          text: 'API Documentation',
          items: [
            { text: 'Accessibility', link: '/api/accessibility' },
            { text: 'Actions', link: '/api/actions' },
            { text: 'Advertising', link: '/api/advertising' },
            { text: 'App Session', link: '/api/app-session' },
            { text: 'Audio', link: '/api/audio' },
            { text: 'Audio Output', link: '/api/audio-output' },
            { text: 'Crypto', link: '/api/crypto' },
            { text: 'Device', link: '/api/device' },
            { text: 'Discovery', link: '/api/discovery' },
            { text: 'Display', link: '/api/display' },
            { text: 'Lifecycle2', link: '/api/lifecycle2' },
            { text: 'Localization', link: '/api/localization' },
            { text: 'Metrics', link: '/api/metrics' },
            { text: 'Network', link: '/api/network' },
            { text: 'Presentation', link: '/api/presentation' },
            { text: 'Speech Synthesis', link: '/api/speech-synthesis' },
            { text: 'Stats', link: '/api/stats' },
            { text: 'Text to Speech', link: '/api/text-to-speech' },
            { text: 'Video Output', link: '/api/video-output' },
            { text: 'Window', link: '/api/window' },
            { text: 'Shared Types', link: '/api/shared' },
            { text: 'Larboard', link: '/api/larboard' },
            { text: 'NRDP', link: '/api/nrdp' }
          ]
        }
      ]
    },
    outline: {
      level: [2, 3],
      label: 'On this page'
    },
    search: {
      provider: 'local'
    },
    appearance: 'force-auto',
    footer: {
      message: ''
    }
  }
})
