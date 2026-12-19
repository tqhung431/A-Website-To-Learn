import { defineConfig, devices } from '@playwright/test';

/**
 * UI tests for the site (tests/ui). They run against the built site served by `astro preview`,
 * so build first: `npm run test:ui` does both. CI: .github/workflows/ui.yml.
 *
 * Only Chromium: the tests check our own pages (accessibility, progress, layout, keyboard),
 * not browser differences.
 */
const PORT = 4321;

export default defineConfig({
  testDir: 'tests/ui',
  fullyParallel: true,
  forbidOnly: !!process.env.CI,
  retries: process.env.CI ? 1 : 0,
  reporter: process.env.CI ? [['github'], ['html', { open: 'never' }]] : 'list',
  use: {
    baseURL: `http://localhost:${PORT}/A-Website-To-Learn/`,
    trace: 'off',
    // Animations only delay the checks; one test turns motion back on on purpose.
    reducedMotion: 'reduce',
  },
  projects: [{ name: 'chromium', use: { ...devices['Desktop Chrome'] } }],
  webServer: {
    command: `npx astro preview --port ${PORT} --ignore-lock`,
    url: `http://localhost:${PORT}/A-Website-To-Learn/`,
    reuseExistingServer: !process.env.CI,
    timeout: 60_000,
  },
});
