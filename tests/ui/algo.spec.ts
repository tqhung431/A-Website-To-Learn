import AxeBuilder from '@axe-core/playwright';
import { expect, test } from '@playwright/test';
import { LAB, THEMES, collectErrors, useTheme } from './helpers';

// The folded reminder cards and their step-through animations (components/algo).
const BSEARCH = 'dsa/06-sorting-searching/03-lab-addr2sym/';
const CARD_PAGES = [
  'dsa/00-getting-started/02-complexity-and-memory/',
  'dsa/01-arrays-lists/01-arrays-and-lists/',
  'dsa/01-arrays-lists/02-lab-dynamic-array/',
  'dsa/01-arrays-lists/03-lab-intrusive-list/',
  'dsa/02-stack-queue/01-stack-queue-ring-buffer/',
  'dsa/02-stack-queue/02-lab-dts-checker/',
  'dsa/02-stack-queue/03-lab-ring-buffer/',
  'dsa/03-hash-tables/01-hash-tables/',
  'dsa/03-hash-tables/02-lab-open-addressing/',
  'dsa/03-hash-tables/03-lab-kconfig-merge/',
  'dsa/04-trees-heaps/01-trees-and-heaps/',
  'dsa/04-trees-heaps/02-lab-timer-queue/',
  'dsa/04-trees-heaps/03-lab-memory-map/',
  'dsa/05-graphs/01-graphs/',
  'dsa/05-graphs/02-lab-task-order/',
  'dsa/05-graphs/03-lab-mesh-routes/',
  'dsa/06-sorting-searching/01-sorting-and-searching/',
  'dsa/06-sorting-searching/02-lab-sort-algorithms/',
  'dsa/06-sorting-searching/03-lab-addr2sym/',
  'dsa/07-dynamic-programming/01-dynamic-programming/',
  'dsa/07-dynamic-programming/02-lab-flash-budget/',
  'dsa/07-dynamic-programming/03-lab-diff-typos/',
  'dsa/08-bit-manipulation/01-bit-manipulation/',
  'dsa/08-bit-manipulation/02-lab-register-bits/',
  'dsa/08-bit-manipulation/03-lab-bitmap-alloc/',
];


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

test('every step of every card: no script errors, drawing stays inside its frame', async ({ page }) => {
  test.setTimeout(240_000);
  await page.emulateMedia({ reducedMotion: 'reduce' }); // no transitions: boxes are final at once
  const errors = collectErrors(page);
  let checked = 0;
  for (const path of CARD_PAGES) {
    await page.goto(path);
    const cards = page.locator('details.algo');
    const n = await cards.count();
    expect(n, path).toBeGreaterThan(0);
    for (let c = 0; c < n; c++) {
      await cards.nth(c).locator(':scope > summary').click();
      const stp = cards.nth(c).locator('.stp');
      if (!(await stp.count())) continue;
      const last = Number(await stp.locator('input[type=range]').getAttribute('max'));
      for (let k = 0; k <= last; k++) {
        await stp.locator('input[type=range]').fill(String(k));
        const bad = await stp.evaluate((root) => {
          const svg = root.querySelector('svg')!;
          const f = svg.getBoundingClientRect();
          const out: string[] = [];
          for (const g of root.querySelectorAll<SVGGElement>('[data-k]')) {
            if (getComputedStyle(g).opacity === '0') continue;
            for (const el of g.querySelectorAll<SVGGraphicsElement>('rect, text, path, line')) {
              const b = el.getBoundingClientRect();
              if (!b.width && !b.height) continue;
              if (b.left < f.left - 1 || b.right > f.right + 1 || b.top < f.top - 1 || b.bottom > f.bottom + 1)
                out.push(`${g.dataset.k} ${el.tagName} ${el.textContent ?? ''}`.trim());
            }
          }
          return out;
        });
        expect(bad, `${path} ${await stp.getAttribute('id')} step ${k + 1}`).toEqual([]);
        checked++;
      }
    }
  }
  expect(checked).toBeGreaterThan(200);
  expect(errors).toEqual([]);
});
