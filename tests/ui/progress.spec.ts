import { expect, test } from '@playwright/test';
import { LAB, LAB_ID } from './helpers';

test('marking a lab done shows up in the sidebar and on the landing page', async ({ page }) => {
  await page.goto(LAB);
  const button = page.locator('.lab-done');
  const sidebarLink = page.locator('#starlight__sidebar a[aria-current="page"]');

  await expect(button).toHaveAttribute('aria-pressed', 'false');
  await expect(sidebarLink).not.toHaveClass(/is-done/);

  await button.click();
  await expect(button).toHaveAttribute('aria-pressed', 'true');
  await expect(button).toContainText('Đã hoàn thành');
  await expect(sidebarLink).toHaveClass(/is-done/); // without a reload

  // Stored under the key the landing page reads.
  const stored = await page.evaluate(() => JSON.parse(localStorage.getItem('embedded-lab:done') || '{}'));
  expect(stored).toEqual({ [LAB_ID]: true });

  await page.goto('');
  await expect(page.locator('.card--dsa .progress__txt')).toHaveText(/^1\/\d+ lab đã xong$/);
  await expect(page.locator('.card--dsa')).toHaveClass(/has-progress/);
  await expect(page.locator('.card--bsp')).not.toHaveClass(/has-progress/);
  await expect(page.locator('.overall__n')).toHaveText('1');
  await expect(page.locator('.mods__dots i.on')).toHaveCount(1);

  // And back.
  await page.goto(LAB);
  await button.click();
  await expect(button).toHaveAttribute('aria-pressed', 'false');
  await expect(sidebarLink).not.toHaveClass(/is-done/);
  await page.goto('');
  await expect(page.locator('.overall')).toBeHidden();
});

test('a done lab keeps its check mark on other pages', async ({ page }) => {
  await page.addInitScript((id) => localStorage.setItem('embedded-lab:done', JSON.stringify({ [id]: true })), LAB_ID);
  await page.goto('dsa/');
  await expect(page.locator(`#starlight__sidebar a[href$="/${LAB_ID}/"]`)).toHaveClass(/is-done/);
  await expect(page.locator('#starlight__sidebar a.is-done')).toHaveCount(1);
});

test('broken progress data does not break the pages', async ({ page }) => {
  await page.addInitScript(() => localStorage.setItem('embedded-lab:done', '{not json'));
  const errors: string[] = [];
  page.on('pageerror', (e) => errors.push(e.message));
  await page.goto('');
  await expect(page.locator('.card--dsa .progress__txt')).toHaveText(/^\d+ lab$/);
  await page.goto(LAB);
  await expect(page.locator('.lab-done')).toHaveAttribute('aria-pressed', 'false');
  expect(errors).toEqual([]);
});
