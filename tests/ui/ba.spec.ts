import { expect, test } from '@playwright/test';
import { collectErrors } from './helpers';

const LAB01 = 'business-analysis/00-foundations/02-lab-problem-statement/';

test('a BA lab: the rubric counts ticks and the model answer opens on click', async ({ page }) => {
  const errors = collectErrors(page);
  await page.goto(LAB01);
  const rubric = page.locator('.rubric');
  const boxes = rubric.locator('input[type=checkbox]');
  await expect(boxes).toHaveCount(10);
  const score = rubric.locator('.rubric-score');
  for (let i = 0; i < 7; i++) await boxes.nth(i).check();
  await expect(score).toContainText('7/10');
  await expect(score).not.toHaveClass(/is-pass/);
  // A click on the label text ticks the box too.
  await rubric.locator('label').nth(7).locator('span').click();
  await expect(score).toContainText('8/10');
  await expect(score).toHaveClass(/is-pass/);

  const answer = page.locator('details.answer');
  await expect(answer).not.toHaveAttribute('open', '');
  await expect(answer.locator('.answer-body')).toBeHidden();
  await answer.locator('summary').click();
  await expect(answer.locator('.answer-body table').first()).toBeVisible();
  expect(errors).toEqual([]);
});
