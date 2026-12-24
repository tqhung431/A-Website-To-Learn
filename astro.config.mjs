// @ts-check
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';
import bitbake from './src/langs/bitbake.mjs';
import dts from './src/langs/dts.mjs';
import redirects from './src/redirects.mjs';

/**
 * Sidebar group for one module whose pages are auto-listed from a folder.
 * Collapsed by default; Starlight opens the group that contains the current page.
 */
/** Astro adds the base to redirect sources but not to destinations: add it here. */
const BASE = '/A-Website-To-Learn';
const withBase = (map) => Object.fromEntries(Object.entries(map).map(([from, to]) => [from, `${BASE}${to}/`]));

const mod = (label, directory) => ({ label, collapsed: true, items: [{ autogenerate: { directory } }] });

export default defineConfig({
  // Deployed to GitHub Pages: https://tqhung431.github.io/A-Website-To-Learn/
  site: 'https://tqhung431.github.io',
  base: BASE,
  redirects: withBase(redirects),
  integrations: [
    starlight({
      title: 'Lab Tự Học',
      description: 'Học BSP, Yocto, firmware, DSA, RTOS, system design, IT business analysis, AI nền tảng và lập trình đồng thời theo dạng lab, cùng tiếng Anh mỗi ngày một cụm từ và tiếng Trung từ con số 0 — bằng tiếng Việt.',
      // The site content is Vietnamese; the repository (folders, code, docs) is English.
      defaultLocale: 'root',
      locales: { root: { label: 'Tiếng Việt', lang: 'vi' } },
      logo: { src: './src/assets/logo.svg', replacesTitle: false },
      social: [
        { icon: 'github', label: 'GitHub', href: 'https://github.com/tqhung431/A-Website-To-Learn' },
      ],
      expressiveCode: {
        // tabWidth: 0 keeps real Tab characters (Makefiles need them when learners copy code).
        tabWidth: 0,
        themes: ['vitesse-black', 'vitesse-light'],
        shiki: { langs: [bitbake, dts] },
        styleOverrides: {
          borderRadius: '8px',
          borderColor: 'var(--el-border)',
          codeFontFamily: "'JetBrains Mono Variable', ui-monospace, monospace",
          codeFontSize: '0.875rem',
          codeLineHeight: '1.65',
          uiFontFamily: "'Be Vietnam Pro', system-ui, sans-serif",
          frames: {
            editorBackground: 'var(--el-code-bg)',
            terminalBackground: 'var(--el-code-bg)',
            editorTabBarBackground: 'var(--el-surface-2)',
            terminalTitlebarBackground: 'var(--el-surface-2)',
            editorActiveTabBackground: 'var(--el-code-bg)',
            editorActiveTabIndicatorTopColor: 'var(--el-accent)',
            frameBoxShadowCssValue: 'none',
          },
        },
      },
      customCss: [
        '@fontsource/be-vietnam-pro/300.css',
        '@fontsource/be-vietnam-pro/400.css',
        '@fontsource/be-vietnam-pro/500.css',
        '@fontsource/be-vietnam-pro/700.css',
        '@fontsource/be-vietnam-pro/800.css',
        '@fontsource-variable/source-serif-4/wght-italic.css',
        '@fontsource-variable/jetbrains-mono/index.css',
        './src/styles/tokens.css',
        './src/styles/docs.css',
        './src/styles/lang.css',
      ],
      components: {
        // Renders the lab info strip under the title of pages whose frontmatter has `lab`.
        PageTitle: './src/components/LabPageTitle.astro',
      },
      sidebar: [
        { label: 'Bắt đầu', items: [{ label: 'Giới thiệu & lộ trình', slug: 'introduction' }] },
        {
          label: 'BSP & Firmware (Yocto)',
          items: [
            { label: 'Tổng quan & lộ trình', slug: 'bsp' },
            mod('Module 0 — Chuẩn bị', 'bsp/00-getting-started'),
            mod('Module 1 — Nền tảng Embedded Linux', 'bsp/01-foundations'),
            mod('Module 2 — Yocto cơ bản', 'bsp/02-yocto-basics'),
            mod('Module 3 — Layer & Recipe', 'bsp/03-layer-recipe'),
            mod('Module 4 — Tuỳ biến image', 'bsp/04-custom-image'),
            mod('Module 5 — Linux kernel', 'bsp/05-kernel'),
            mod('Module 6 — Device tree', 'bsp/06-device-tree'),
            mod('Module 7 — U-Boot', 'bsp/07-u-boot'),
            mod('Module 8 — BSP layer & MACHINE', 'bsp/08-bsp-layer'),
            mod('Module 9 — Driver', 'bsp/09-driver'),
            mod('Module 10 — SDK, devtool, debug', 'bsp/10-sdk-devtool-debug'),
            mod('Module 11 — Buildroot', 'bsp/11-buildroot'),
            mod('Module 12 — Nâng cao: OTA, secure boot, boot time', 'bsp/12-advanced'),
          ],
        },
        {
          label: 'DSA — cấu trúc dữ liệu & giải thuật (C/C++/Rust/Python)',
          items: [
            { label: 'Tổng quan & lộ trình', slug: 'dsa' },
            mod('Module 0 — Nền tảng', 'dsa/00-getting-started'),
            mod('Module 1 — Mảng & danh sách liên kết', 'dsa/01-arrays-lists'),
            mod('Module 2 — Stack, queue & ring buffer', 'dsa/02-stack-queue'),
            mod('Module 3 — Hash table', 'dsa/03-hash-tables'),
            mod('Module 4 — Cây & heap', 'dsa/04-trees-heaps'),
            mod('Module 5 — Đồ thị', 'dsa/05-graphs'),
            mod('Module 6 — Sắp xếp & tìm kiếm', 'dsa/06-sorting-searching'),
            mod('Module 7 — Quy hoạch động', 'dsa/07-dynamic-programming'),
            mod('Module 8 — Thao tác bit', 'dsa/08-bit-manipulation'),
          ],
        },
        {
          label: 'RTOS (FreeRTOS trên Cortex-M)',
          items: [
            { label: 'Tổng quan & lộ trình', slug: 'rtos' },
            mod('Module 0 — Chuẩn bị: từ bare metal tới task', 'rtos/00-getting-started'),
            mod('Module 1 — Task & scheduler', 'rtos/01-tasks-scheduler'),
            mod('Module 2 — Giao tiếp giữa task', 'rtos/02-communication'),
            mod('Module 3 — Đồng bộ: mutex & deadlock', 'rtos/03-synchronization'),
            mod('Module 4 — Ngắt và RTOS', 'rtos/04-interrupts'),
            mod('Module 5 — Timer, event group, notification', 'rtos/05-timers-events'),
            mod('Module 6 — Bộ nhớ', 'rtos/06-memory'),
            mod('Module 7 — Bên trong kernel', 'rtos/07-kernel-internals'),
            mod('Module 8 — Thời gian thực đo được', 'rtos/08-real-time-analysis'),
            mod('Module 9 — Zephyr', 'rtos/09-zephyr'),
          ],
        },
        {
          label: 'System design (hệ thống web)',
          items: [
            { label: 'Tổng quan & lộ trình', slug: 'system-design' },
            mod('Module 0 — Đo trước khi thiết kế', 'system-design/00-foundations'),
            mod('Module 1 — Cân bằng tải', 'system-design/01-load-balancing'),
            mod('Module 2 — Cache', 'system-design/02-caching'),
            mod('Module 3 — Chịu lỗi', 'system-design/03-resilience'),
            mod('Module 4 — Giới hạn tải', 'system-design/04-rate-limiting'),
            mod('Module 5 — Hàng đợi', 'system-design/05-queues'),
            mod('Module 6 — Dữ liệu', 'system-design/06-data'),
            mod('Module 7 — Nhất quán', 'system-design/07-consensus'),
            mod('Module 8 — Vận hành', 'system-design/08-operations'),
            mod('Module 9 — Ghép lại', 'system-design/09-case-study'),
          ],
        },
        {
          label: 'Business analysis (BA)',
          items: [
            { label: 'Tổng quan & lộ trình', slug: 'business-analysis' },
            mod('Module 0 — IT BA làm gì', 'business-analysis/00-foundations'),
            mod('Module 1 — Các bên liên quan', 'business-analysis/01-stakeholders'),
            mod('Module 2 — Thu thập thông tin', 'business-analysis/02-elicitation'),
            mod('Module 3 — Mô hình quy trình', 'business-analysis/03-process'),
            mod('Module 4 — Yêu cầu, use case & SRS', 'business-analysis/04-requirements'),
            mod('Module 5 — Ưu tiên, backlog & sprint', 'business-analysis/05-prioritisation'),
            mod('Module 6 — Dữ liệu, giao diện & API', 'business-analysis/06-data-ui'),
            mod('Module 7 — Kiểm chứng, thay đổi & SQL', 'business-analysis/07-validation'),
            mod('Module 8 — Ghép lại: BRD & trình bày', 'business-analysis/08-capstone'),
          ],
        },
        {
          label: 'AI nền tảng (học máy → LLM)',
          items: [
            { label: 'Tổng quan & lộ trình', slug: 'ai' },
            mod('Module 0 — AI là gì, máy học thế nào', 'ai/00-foundations'),
            mod('Module 1 — Toán vừa đủ', 'ai/01-math'),
            mod('Module 2 — Hồi quy & quá khớp', 'ai/02-regression'),
            mod('Module 3 — Phân loại & đánh giá', 'ai/03-classification'),
            mod('Module 4 — Mạng nơ-ron', 'ai/04-neural-networks'),
            mod('Module 5 — Văn bản thành số', 'ai/05-text'),
            mod('Module 6 — Attention & transformer', 'ai/06-transformers'),
            mod('Module 7 — LLM trong thực tế', 'ai/07-llms'),
            mod('Module 8 — Ghép lại: RAG', 'ai/08-capstone'),
          ],
        },
        {
          label: 'AI agent trong phát triển',
          items: [
            { label: 'Tổng quan & lộ trình', slug: 'agents' },
            mod('Module 0 — Agent là gì, khi nào dùng', 'agents/00-foundations'),
            mod('Module 1 — Token, model, effort', 'agents/01-models-cost'),
            mod('Module 2 — Viết brief', 'agents/02-briefing'),
            mod('Module 3 — Chu trình một task', 'agents/03-cycle'),
            mod('Module 4 — Kiểm chứng', 'agents/04-verification'),
            mod('Module 5 — Ngữ cảnh & cache', 'agents/05-context'),
            mod('Module 6 — Chia việc & chọn model', 'agents/06-delegation'),
            mod('Module 7 — An toàn', 'agents/07-safety'),
            mod('Module 8 — Đo & playbook', 'agents/08-capstone'),
            { label: 'Ví dụ trọn vẹn: brief → merge', slug: 'agents/worked-example' },
            { label: 'Phiên thật: ghi lại và đo', slug: 'agents/recorded-session' },
          ],
        },
        {
          label: 'Concurrency (C, C++, Rust)',
          items: [
            { label: 'Tổng quan & lộ trình', slug: 'concurrency' },
            mod('Module 0 — Luồng & data race', 'concurrency/00-threads'),
            mod('Module 1 — Mutex & bất biến', 'concurrency/01-mutex'),
            mod('Module 2 — Condition variable', 'concurrency/02-condvar'),
            mod('Module 3 — Deadlock & RW lock', 'concurrency/03-rwlock'),
            mod('Module 4 — Thread pool', 'concurrency/04-thread-pool'),
            mod('Module 5 — Atomics & memory order', 'concurrency/05-atomics'),
            mod('Module 6 — Lock-free', 'concurrency/06-lock-free'),
            mod('Module 7 — Hiệu năng đa lõi', 'concurrency/07-performance'),
            mod('Module 8 — Capstone: cache', 'concurrency/08-capstone'),
          ],
        },
        {
          label: 'Tiếng Anh (mỗi ngày một cụm từ)',
          items: [
            { label: 'Tổng quan & cách học', slug: 'english' },
            { label: 'Cụm từ hôm nay', slug: 'english/today' },
            { label: 'Kho cụm từ', slug: 'english/library' },
            { label: 'Cách shadowing', slug: 'english/shadowing' },
          ],
        },
        {
          label: 'Tiếng Trung (từ con số 0)',
          items: [
            { label: 'Tổng quan & lộ trình', slug: 'chinese' },
            mod('Module 0 — Pinyin, thanh điệu, chữ Hán', 'chinese/00-pinyin'),
            mod('Module 1 — Chào hỏi & giới thiệu', 'chinese/01-greetings'),
            mod('Module 2 — Số, ngày, giờ', 'chinese/02-numbers-time'),
            mod('Module 3 — Gia đình & công việc', 'chinese/03-people'),
            mod('Module 4 — Ăn uống & gọi món', 'chinese/04-food'),
            mod('Module 5 — Mua sắm & trả giá', 'chinese/05-shopping'),
            mod('Module 6 — Hỏi đường & đi lại', 'chinese/06-directions'),
            mod('Module 7 — Một ngày của tôi', 'chinese/07-daily-life'),
            mod('Module 8 — Hẹn gặp & gọi điện', 'chinese/08-plans'),
            mod('Module 9 — Phòng luyện nói', 'chinese/09-capstone'),
          ],
        },
        // New track: create src/content/docs/<track>/ and add a group like the ones above.
        { label: 'Đóng góp nội dung', items: [{ label: 'Cách thêm bài / thêm track', slug: 'contributing' }] },
      ],
    }),
  ],
});
