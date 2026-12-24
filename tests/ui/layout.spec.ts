import { expect, test } from '@playwright/test';
import { LAB } from './helpers';

const WIDTHS = [320, 375, 768, 1024, 1440];
const PAGES = [
  '',
  LAB,
  'dsa/',
  'rtos/01-tasks-scheduler/02-lab-scheduler-trace/',
  'system-design/01-load-balancing/02-lab-balancing-algorithms/',
  'system-design/01-load-balancing/01-load-balancing/', // diagrams
  'business-analysis/01-stakeholders/02-lab-stakeholder-map/', // wide tables in a model answer
  'business-analysis/02-elicitation/02-lab-interview-notes/', // wide observation table
  'business-analysis/07-validation/03-lab-change-requests/', // wide impact table
  'business-analysis/05-prioritisation/03-lab-sprint-backlog/', // ticket and sprint tables
  'business-analysis/06-data-ui/05-lab-api-spec/', // field mapping and behaviour tables
  'business-analysis/08-capstone/03-lab-presentation/', // options table, pilot chart
  'ai/03-classification/03-lab-metrics/', // wide demo output, metrics table
  'ai/08-capstone/02-lab-rag/', // long prompt lines in the demo output
  'ai/06-transformers/01-attention/', // attention and transformer diagrams
  'rtos/04-interrupts/01-interrupts-and-rtos/', // quiz options with long identifiers
  'bsp/08-bsp-layer/02-lab-custom-machine/',
  'concurrency/00-threads/02-lab-histogram/', // TSan report, long code lines
  'concurrency/01-mutex/02-lab-bank/', // lock-order-inversion report
  'concurrency/02-condvar/01-condition-variables/', // wait-loop diagram
  'concurrency/03-rwlock/02-lab-rwlock/',
  'concurrency/04-thread-pool/02-lab-thread-pool/',
  'concurrency/05-atomics/01-memory-order/', // long two-column code block
  'concurrency/06-lock-free/02-lab-lockfree-stack/',
  'concurrency/07-performance/01-caches-and-false-sharing/', // bar chart diagram
  'concurrency/08-capstone/02-lab-cache/', // ASan report line
  'agents/00-foundations/02-lab-agent-loop/', // transcript output
  'agents/03-cycle/02-lab-plan-loop/', // plan log output
  'agents/04-verification/02-lab-diff-guard/', // unified diff with long lines
  'agents/05-context/02-lab-session-cost/', // wide strategy table output
  'agents/06-delegation/01-subagents-and-routing/', // shell loop, subagent files
  'agents/06-delegation/02-lab-task-router/', // routing table output
  'agents/07-safety/02-lab-permissions/', // long shell commands in output
  'agents/recorded-session/', // prompts, quotes, result tables
  'agents/worked-example/', // long prompt and diff lines, cost table
  'agents/08-capstone/02-lab-worklog/', // worklog table output
  'english/today/', // daily phrase card, speech toolbar
  'chinese/00-pinyin/01-pinyin-tones/', // tone chart, pinyin tables
  'chinese/04-food/02-practice/', // role-play dialogue, word chips
  'chinese/08-plans/01-lesson/', // vocabulary table at 320px
  'chinese/09-capstone/01-practice-room/',
];

for (const width of WIDTHS) {
  test(`no sideways scrolling at ${width}px`, async ({ page }) => {
    await page.setViewportSize({ width, height: 800 });
    for (const path of PAGES) {
      await page.goto(path);
      const { scroll, view } = await page.evaluate(() => ({
        scroll: document.documentElement.scrollWidth,
        view: document.documentElement.clientWidth,
      }));
      expect(scroll, `/${path} is ${scroll}px wide in a ${view}px window`).toBeLessThanOrEqual(view);
    }
  });
}

test('keyboard: every tab stop on the landing page shows a focus ring', async ({ page }) => {
  await page.goto('');
  const stops: { name: string; ring: boolean }[] = [];
  // Walk the whole page once: stop when focus leaves the document (past the last link).
  for (let i = 0; i < 200; i++) {
    await page.keyboard.press('Tab');
    const stop = await page.evaluate(() => {
      const e = document.activeElement as HTMLElement | null;
      if (!e || e === document.body) return null;
      const s = getComputedStyle(e);
      return {
        name: (e.getAttribute('aria-label') || e.textContent || e.tagName).replace(/\s+/g, ' ').trim().slice(0, 40),
        ring: s.outlineStyle !== 'none' && parseFloat(s.outlineWidth) > 0,
      };
    });
    if (!stop) break;
    stops.push(stop);
  }
  expect(stops.length).toBeGreaterThan(30);
  expect(stops[0].name).toBe('Bỏ qua tới nội dung'); // the skip link comes first
  expect(stops.filter((s) => !s.ring).map((s) => s.name)).toEqual([]);
});

test('the skip link moves focus past the navigation', async ({ page }) => {
  await page.goto('');
  await page.keyboard.press('Tab');
  await page.keyboard.press('Enter');
  await expect(page).toHaveURL(/#main$/);
});
