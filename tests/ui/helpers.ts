import type { Page } from '@playwright/test';

export const THEMES = ['dark', 'light'] as const;
export type Theme = (typeof THEMES)[number];

/** A lab page used by several tests: it has the lab strip and the "mark as done" button. */
export const LAB = 'dsa/06-sorting-searching/02-lab-sort-algorithms/';
export const LAB_ID = 'dsa/06-sorting-searching/02-lab-sort-algorithms';

/** Pick the theme before any page script runs. Starlight and the landing page share this key. */
export async function useTheme(page: Page, theme: Theme) {
  await page.addInitScript((t) => localStorage.setItem('starlight-theme', t), theme);
}

/** Collect uncaught errors and console errors, to assert on at the end of a test. */
export function collectErrors(page: Page) {
  const errors: string[] = [];
  page.on('pageerror', (e) => errors.push(e.message));
  page.on('console', (m) => {
    if (m.type() === 'error') errors.push(m.text());
  });
  return errors;
}
