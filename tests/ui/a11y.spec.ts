import AxeBuilder from '@axe-core/playwright';
import { expect, test } from '@playwright/test';
import { LAB, THEMES, useTheme } from './helpers';

// One page of each kind: landing, track overviews, lab pages of every track, plain pages, 404.
const PAGES = [
  '',
  'introduction/',
  'bsp/',
  'dsa/',
  'rtos/',
  'system-design/',
  'business-analysis/',
  'business-analysis/00-foundations/02-lab-problem-statement/', // case files, model answer
  'business-analysis/01-stakeholders/01-stakeholders/', // BA diagrams and cards
  'business-analysis/03-process/03-lab-to-be/', // swimlane diagram
  'business-analysis/04-requirements/03-lab-acceptance-criteria/', // gherkin blocks
  'business-analysis/06-data-ui/03-lab-wireframe/', // phone wireframes
  'business-analysis/04-requirements/04-lab-use-case/', // use case spec table
  'business-analysis/07-validation/04-lab-sql/', // SQL blocks, download link
  'ai/',
  'ai/04-neural-networks/01-neural-networks/', // AI diagrams and cards
  'ai/07-llms/03-lab-evals/', // eval tables
  'concurrency/',
  'concurrency/01-mutex/01-mutex-invariants/', // tabs, lock-order diagram
  'concurrency/02-condvar/02-lab-blocking-queue/', // break-it table, troubleshooting
  'concurrency/06-lock-free/01-cas-and-aba/', // ABA diagram, MPMC code
  'concurrency/08-capstone/02-lab-cache/', // troubleshooting table
  'agents/',
  'agents/01-models-cost/01-tokens-models-effort/', // price table, model ladder diagram
  'agents/04-verification/02-lab-diff-guard/', // diff block, break-it table
  'agents/recorded-session/', // prompts, quotes, result tables
  'agents/worked-example/', // prompts, diffs, cost table
  'agents/07-safety/02-lab-permissions/', // permission replay output
  'english/today/', // daily phrase, speech tools
  'english/library/',
  'chinese/',
  'chinese/00-pinyin/02-tone-practice/', // tone drill, listening quiz
  'chinese/01-greetings/02-practice/', // role-play, word order, say it
  LAB,
  'dsa/00-getting-started/03-lab-test-harness/',
  'rtos/01-tasks-scheduler/02-lab-scheduler-trace/',
  'system-design/01-load-balancing/03-lab-reverse-proxy/',
  'system-design/02-caching/01-caching/', // diagrams
  'dsa/05-graphs/01-graphs/', // diagrams with fixed DFS colours
  'rtos/03-synchronization/01-semaphores-mutexes/', // Gantt diagrams
  'bsp/06-device-tree/',
  'bsp/12-advanced/01-ota-and-ab/', // BSP diagrams
  'contributing/',
  '404',
];
const WCAG = ['wcag2a', 'wcag2aa', 'wcag21a', 'wcag21aa'];

/** One line per failing element, so the CI log says what to fix. */
const describe = (violations: Awaited<ReturnType<AxeBuilder['analyze']>>['violations']) =>
  violations.flatMap((v) =>
    v.nodes.map((n) => `${v.impact} ${v.id}: ${n.target.join(' ')} — ${n.failureSummary?.split('\n').slice(1).join(' ').trim()}`),
  );

for (const theme of THEMES) {
  test.describe(`axe, ${theme} theme`, () => {
    for (const path of PAGES) {
      test(`/${path}`, async ({ page }) => {
        await useTheme(page, theme);
        await page.goto(path);
        const { violations } = await new AxeBuilder({ page })
          .withTags(WCAG)
          // Starlight's search button: its name is "Tìm kiếm", and the visible text adds the
          // "Ctrl K" shortcut hint, which axe reads as a label/name mismatch. Starlight's markup.
          .exclude('button[data-open-modal]')
          .analyze();
        expect(describe(violations)).toEqual([]);
      });
    }

    test('every tab of the landing console', async ({ page }) => {
      await useTheme(page, theme);
      await page.goto('');
      for (const tab of ['bsp', 'dsa', 'rtos', 'sysd']) {
        await page.click(`#tab-${tab}`);
        const { violations } = await new AxeBuilder({ page }).include('.term').withTags(WCAG).analyze();
        expect(describe(violations), `console tab ${tab}`).toEqual([]);
      }
    });
  });
}
