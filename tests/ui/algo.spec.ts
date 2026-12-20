import AxeBuilder from '@axe-core/playwright';
import { expect, test } from '@playwright/test';
import { LAB, THEMES, collectErrors, useTheme } from './helpers';

// The folded reminder cards and their step-through animations (components/algo).
const BSEARCH = 'dsa/06-sorting-searching/03-lab-addr2sym/';

test('reminder card: closed at first, opens on click, the stepper walks forward and back', async ({ page }) => {
  const errors = collectErrors(page);
  await page.goto(BSEARCH);
  const card = page.locator('details.algo').first();
  const stp = card.locator('.stp');
  await expect(stp).toBeHidden();
  await card.locator(':scope > summary').click();
  await expect(stp).toBeVisible();

  const note = stp.locator('.stp-note');
  const hi = stp.locator('[data-k="hi"]');
  await expect(note).toContainText('Bước 1/9');
  const hiAt0 = await hi.evaluate((g) => (g as SVGGElement).style.transform);
  expect(hiAt0).toContain('translate(');
  for (let i = 0; i < 2; i++) await stp.locator('button[data-a=next]').click();
  await expect(note).toContainText('Bước 3/9');
  await expect(stp.locator('.stp-code li.on')).toHaveCount(1);
  await expect(stp.locator('.stp-code li.on')).toContainText('hi = mid');
  expect(await hi.evaluate((g) => (g as SVGGElement).style.transform)).not.toBe(hiAt0);
  await stp.locator('button[data-a=first]').click();
  await expect(note).toContainText('Bước 1/9');
  expect(await hi.evaluate((g) => (g as SVGGElement).style.transform)).toBe(hiAt0);

  // The slider jumps straight to the last step; Play from there starts over.
  await stp.locator('input[type=range]').fill('8');
  await expect(note).toContainText('Bước 9/9');
  await stp.locator('.stp-play').click();
  await expect(note).toContainText('Bước 1/9');
  await expect(stp.locator('.stp-play')).toHaveAttribute('aria-label', 'Dừng');
  await stp.locator('.stp-play').click();
  await expect(stp.locator('.stp-play')).toHaveAttribute('aria-label', 'Chạy');
  expect(errors).toEqual([]);
});

for (const theme of THEMES) {
  test(`reminder cards pass axe when open, ${theme} theme`, async ({ page }) => {
    await useTheme(page, theme);
    for (const path of [BSEARCH, LAB]) {
      await page.goto(path);
      await page.locator('details.algo > summary').first().click();
      await page.locator('details.algo .stp-all > summary').first().click();
      const { violations } = await new AxeBuilder({ page }).include('details.algo')
        .withTags(['wcag2a', 'wcag2aa', 'wcag21a', 'wcag21aa']).analyze();
      expect(violations.map((v) => `${v.id}: ${v.nodes.map((n) => n.target.join(' ')).join(', ')}`), path).toEqual([]);
    }
  });
}
