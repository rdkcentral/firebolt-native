import { defineConfig } from 'vitepress'

export default defineConfig({
  base: process.env.GITHUB_PAGES ? '/firebolt-native/api-docs/' : '/',
  title: 'Firebolt Native API Documentation',
  description: 'C++ API documentation for Firebolt 9 Native client',
  head: [
    ['link', { rel: 'icon', href: process.env.GITHUB_PAGES ? '/firebolt-native/api-docs/firebolt-logo-small.png' : '/firebolt-logo-small.png' }]
  ],
  themeConfig: {
    nav: [
      { text: 'Home', link: '/' },
      { text: 'Core', link: '/api-docs/api/core/' },
      { text: 'NRDP', link: '/api-docs/api/extension/nrdp/' },
      { text: 'Larboard', link: '/api-docs/api/extension/larboard/' }
    ],
    sidebar: {
      '/api-docs/api/core/': [
        {
          text: 'Core APIs',
          items: [
            { text: 'Overview', link: '/api-docs/api/core/' },
            { text: 'Accessibility', link: '/api-docs/api/core/accessibility' },
            { text: 'Actions', link: '/api-docs/api/core/actions' },
            { text: 'Advertising', link: '/api-docs/api/core/advertising' },
            { text: 'App Session', link: '/api-docs/api/core/app-session' },
            { text: 'Audio', link: '/api-docs/api/core/audio' },
            { text: 'Audio Output', link: '/api-docs/api/core/audio-output' },
            { text: 'Device', link: '/api-docs/api/core/device' },
            { text: 'Discovery', link: '/api-docs/api/core/discovery' },
            { text: 'Display', link: '/api-docs/api/core/display' },
            { text: 'Lifecycle2', link: '/api-docs/api/core/lifecycle2' },
            { text: 'Localization', link: '/api-docs/api/core/localization' },
            { text: 'Metrics', link: '/api-docs/api/core/metrics' },
            { text: 'Network', link: '/api-docs/api/core/network' },
            { text: 'Presentation', link: '/api-docs/api/core/presentation' },
            { text: 'Speech Synthesis', link: '/api-docs/api/core/speech-synthesis' },
            { text: 'Stats', link: '/api-docs/api/core/stats' },
            { text: 'Text to Speech', link: '/api-docs/api/core/text-to-speech' },
            { text: 'Video Output', link: '/api-docs/api/core/video-output' },
            { text: 'Window', link: '/api-docs/api/core/window' }
          ]
        }
      ],
      '/api-docs/api/extension/nrdp/': [
        {
          text: 'Extension APIs',
          items: [
            { text: 'NRDP', link: '/api-docs/api/extension/nrdp/' }
          ]
        }
      ],
      '/api-docs/api/extension/larboard/': [
        {
          text: 'Extension APIs',
          items: [
            { text: 'Larboard', link: '/api-docs/api/extension/larboard/' }
          ]
        }
      ],
      '/api-docs/api/secure/': [
        {
          text: 'Secure APIs',
          items: [
            { text: 'Coming Soon', link: '/api-docs/api/secure/' }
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
