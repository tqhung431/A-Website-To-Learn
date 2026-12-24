import { expect, test } from '@playwright/test';
import { collectErrors, LAB } from './helpers';

test('no script errors on the main pages', async ({ page }) => {
  const errors = collectErrors(page);
  for (const path of ['', 'introduction/', 'bsp/', 'dsa/', 'rtos/', 'system-design/', 'business-analysis/', 'ai/', 'concurrency/', 'agents/', 'english/', 'english/today/', 'chinese/', LAB]) await page.goto(path);
  expect(errors).toEqual([]);
});

test('console tabs: click, arrow keys, one panel at a time', async ({ page }) => {
  await page.goto('');
  const panel = (k: string) => page.locator(`#sess-${k}`);
  await expect(panel('bsp')).toBeVisible();
  await expect(panel('dsa')).toBeHidden();

  await page.click('#tab-agents');
  await expect(page.locator('#tab-agents')).toHaveAttribute('aria-selected', 'true');
  await expect(panel('agents')).toBeVisible();
  await expect(panel('bsp')).toBeHidden();

  await page.keyboard.press('ArrowRight'); // wraps around to the first tab
  await expect(page.locator('#tab-bsp')).toBeFocused();
  await expect(panel('bsp')).toBeVisible();
  await page.keyboard.press('ArrowLeft');
  await expect(page.locator('#tab-agents')).toBeFocused();
  await expect(page.locator('[role=tab][tabindex="0"]')).toHaveCount(1); // roving tabindex
});

test.describe('with motion', () => {
  test.use({ reducedMotion: 'no-preference' });

  test('the console rotates on its own until a tab is picked', async ({ page }) => {
    await page.clock.install();
    await page.goto('');
    await expect(page.locator('#sess-bsp')).toBeVisible();
    // The timer starts once the console is on screen (an IntersectionObserver callback).
    await expect(page.locator('#tab-bsp')).toHaveClass(/is-timing/);
    await page.clock.runFor(7_500);
    await expect(page.locator('#sess-dsa')).toBeVisible();
    await page.click('#tab-bsp');
    await page.clock.runFor(20_000);
    await expect(page.locator('#sess-bsp')).toBeVisible(); // stopped
  });

  test('every section is revealed after scrolling through the page', async ({ page }) => {
    await page.goto('');
    const height = await page.evaluate(() => document.documentElement.scrollHeight);
    for (let y = 0; y <= height; y += 500) {
      await page.evaluate((top) => scrollTo(0, top), y);
      await page.waitForTimeout(30);
    }
    await expect(page.locator('[data-reveal]:not(.is-in)')).toHaveCount(0);
  });
});

test('with reduced motion nothing is hidden', async ({ page }) => {
  await page.goto('');
  const hidden = await page.$$eval('[data-reveal]', (els) => els.filter((e) => getComputedStyle(e).opacity !== '1').length);
  expect(hidden).toBe(0);
  await expect(page.locator('#sess-bsp li').first()).toHaveCSS('opacity', '1');
});

test('without JavaScript all content is visible', async ({ browser }) => {
  const ctx = await browser.newContext({ javaScriptEnabled: false });
  const page = await ctx.newPage();
  await page.goto('');
  await expect(page.locator('h1')).toBeVisible();
  await expect(page.locator('.card')).toHaveCount(10);
  for (const card of await page.locator('.card').all()) await expect(card).toBeVisible();
  await expect(page.locator('#sess-bsp li').first()).toHaveCSS('opacity', '1');
  await ctx.close();
});

test('the theme button switches and remembers the theme', async ({ page }) => {
  // Only on the first load: the init script runs again on every navigation.
  await page.addInitScript(() => {
    if (!localStorage.getItem('starlight-theme')) localStorage.setItem('starlight-theme', 'dark');
  });
  await page.goto('');
  await expect(page.locator('html')).toHaveAttribute('data-theme', 'dark');
  await page.click('.theme');
  await expect(page.locator('html')).toHaveAttribute('data-theme', 'light');
  await page.goto(LAB); // the docs follow the same key
  await expect(page.locator('html')).toHaveAttribute('data-theme', 'light');
});
