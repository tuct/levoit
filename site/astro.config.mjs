// The documentation site, https://tuct.github.io/levoit/. Its pages are the
// repo's markdown, copied in by prepare.py; see README.md here.
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';
import { readFileSync } from 'node:fs';

const sidebar = JSON.parse(readFileSync(new URL('./sidebar.json', import.meta.url)));

export default defineConfig({
  site: 'https://tuct.github.io',
  base: '/levoit',
  integrations: [
    starlight({
      title: 'Levoit ESPHome',
      description: 'Local firmware for Levoit air purifiers and humidifiers. No cloud, native Home Assistant.',
      logo: { light: './src/assets/logo.svg', dark: './src/assets/logo-dark.svg' },
      favicon: '/docs/images/logo/levoit-esphome.svg',
      head: [
        { tag: 'meta', attrs: { property: 'og:image', content: 'https://tuct.github.io/levoit/docs/images/social-preview.png' } },
        { tag: 'meta', attrs: { name: 'twitter:card', content: 'summary_large_image' } },
        { tag: 'meta', attrs: { name: 'twitter:image', content: 'https://tuct.github.io/levoit/docs/images/social-preview.png' } },
      ],
      social: [
        { icon: 'github', label: 'GitHub', href: 'https://github.com/tuct/levoit' },
        { icon: 'heart', label: 'Support me on Ko-fi', href: 'https://ko-fi.com/P4P721ETB5' },
      ],
      editLink: { baseUrl: 'https://github.com/tuct/levoit/edit/main/' },
      customCss: ['./src/styles/custom.css'],
      sidebar,
      pagination: true,
    }),
  ],
});
