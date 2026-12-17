// @ts-check
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';
import bitbake from './src/langs/bitbake.mjs';
import dts from './src/langs/dts.mjs';

export default defineConfig({
  // GitHub Pages: https://tqhung431.github.io/A-Website-To-Learn/
  site: 'https://tqhung431.github.io',
  base: '/A-Website-To-Learn',
  integrations: [
    starlight({
      title: 'Embedded Lab',
      description: 'Học BSP, Yocto và lập trình firmware theo dạng lab — bằng tiếng Việt.',
      defaultLocale: 'root',
      locales: { root: { label: 'Tiếng Việt', lang: 'vi' } },
      // tabWidth: 0 = giu nguyen ky tu Tab (Makefile can Tab that khi nguoi hoc copy)
      expressiveCode: { tabWidth: 0, shiki: { langs: [bitbake, dts] } },
      customCss: ['./src/styles/custom.css'],
      components: {
        // Hiển thị khung thông tin lab ở đầu mỗi bài có frontmatter `lab`
        PageTitle: './src/components/LabPageTitle.astro',
      },
      sidebar: [
        { label: 'Bắt đầu', items: [{ label: 'Giới thiệu & lộ trình', slug: 'gioi-thieu' }] },
        {
          label: 'BSP & Firmware (Yocto)',
          items: [
            { label: 'Module 0 — Chuẩn bị', items: [{ autogenerate: { directory: 'bsp/00-chuan-bi' } }] },
            { label: 'Module 1 — Nền tảng Embedded Linux', items: [{ autogenerate: { directory: 'bsp/01-nen-tang' } }] },
            { label: 'Module 2 — Yocto cơ bản', items: [{ autogenerate: { directory: 'bsp/02-yocto-co-ban' } }] },
            { label: 'Module 3 — Layer & Recipe', items: [{ autogenerate: { directory: 'bsp/03-layer-recipe' } }] },
            { label: 'Module 4 — Tuỳ biến image', items: [{ autogenerate: { directory: 'bsp/04-tuy-bien-image' } }] },
            { label: 'Module 5 — Linux kernel', items: [{ autogenerate: { directory: 'bsp/05-kernel' } }] },
            { label: 'Module 6 — Device tree', items: [{ autogenerate: { directory: 'bsp/06-device-tree' } }] },
            { label: 'Module 7 — U-Boot', items: [{ autogenerate: { directory: 'bsp/07-u-boot' } }] },
            { label: 'Module 8 — BSP layer & MACHINE', items: [{ autogenerate: { directory: 'bsp/08-bsp-layer' } }] },
            { label: 'Module 9 — Driver', items: [{ autogenerate: { directory: 'bsp/09-driver' } }] },
            { label: 'Module 10 — SDK, devtool, debug', items: [{ autogenerate: { directory: 'bsp/10-sdk-devtool-debug' } }] },
            { label: 'Module 11 — Buildroot', items: [{ autogenerate: { directory: 'bsp/11-buildroot' } }] },
            { label: 'Module 12 — Nâng cao: OTA, secure boot, boot time', items: [{ autogenerate: { directory: 'bsp/12-nang-cao' } }] },
          ],
        },
        // Track mới: tạo thư mục src/content/docs/<track>/ rồi thêm một nhóm như dưới đây.
        { label: 'DSA (sắp có)', collapsed: true, items: [{ autogenerate: { directory: 'dsa' } }] },
        { label: 'Đóng góp nội dung', items: [{ label: 'Cách thêm bài / thêm track', slug: 'dong-gop' }] },
      ],
    }),
  ],
});
