import { expect, test } from '@playwright/test';
import { collectErrors } from './helpers';

// Every System design, DSA and RTOS theory page carries diagrams (src/components/diagrams).
const THEORY = [
  '00-foundations/01-measure-first/',
  '01-load-balancing/01-load-balancing/',
  '02-caching/01-caching/',
  '03-resilience/01-resilience/',
  '04-rate-limiting/01-rate-limiting/',
  '05-queues/01-queues/',
  '06-data/01-data/',
  '07-consensus/01-consensus/',
  '08-operations/01-operations/',
  '09-case-study/01-url-shortener-design/',
].map((p) => `system-design/${p}`).concat([
  '00-getting-started/02-complexity-and-memory/',
  '01-arrays-lists/01-arrays-and-lists/',
  '02-stack-queue/01-stack-queue-ring-buffer/',
  '03-hash-tables/01-hash-tables/',
  '04-trees-heaps/01-trees-and-heaps/',
  '05-graphs/01-graphs/',
  '06-sorting-searching/01-sorting-and-searching/',
  '07-dynamic-programming/01-dynamic-programming/',
  '08-bit-manipulation/01-bit-manipulation/',
].map((p) => `dsa/${p}`)).concat([
  '00-getting-started/01-what-is-rtos/',
  '01-tasks-scheduler/01-tasks-and-scheduler/',
  '02-communication/01-queues-and-buffers/',
  '03-synchronization/01-semaphores-mutexes/',
  '04-interrupts/01-interrupts-and-rtos/',
  '05-timers-events/01-timers-events-notifications/',
  '06-memory/01-memory/',
  '07-kernel-internals/01-kernel-internals/',
  '08-real-time-analysis/01-real-time-analysis/',
  '09-zephyr/01-zephyr/',
].map((p) => `rtos/${p}`), ...[
  '00-foundations/01-what-ba-does/',
  '01-stakeholders/01-stakeholders/',
  '01-stakeholders/02-lab-stakeholder-map/',
  '02-elicitation/01-elicitation/',
  '02-elicitation/03-lab-root-cause/',
  '03-process/01-process-modelling/',
  '03-process/03-lab-to-be/',
  '04-requirements/01-requirements/',
  '05-prioritisation/01-prioritisation/',
  '05-prioritisation/02-lab-story-map/',
  '06-data-ui/01-data-and-ui/',
  '06-data-ui/03-lab-wireframe/',
  '06-data-ui/04-api-integration/',
  '07-validation/01-validation/',
  '08-capstone/01-brd-and-presenting/',
  '08-capstone/03-lab-presentation/',
].map((p) => `business-analysis/${p}`), ...[
  '',
  '00-foundations/01-what-is-ai/',
  '01-math/01-just-enough-math/',
  '02-regression/01-regression/',
  '03-classification/01-classification/',
  '04-neural-networks/01-neural-networks/',
  '05-text/01-text-as-numbers/',
  '06-transformers/01-attention/',
  '07-llms/01-llms-in-practice/',
  '08-capstone/01-rag/',
].map((p) => `ai/${p}`), ...[
  '00-threads/01-threads-and-races/',
  '01-mutex/01-mutex-invariants/',
  '02-condvar/01-condition-variables/',
  '03-rwlock/01-deadlock-and-rwlock/',
  '04-thread-pool/01-thread-pools/',
  '05-atomics/01-memory-order/',
  '06-lock-free/01-cas-and-aba/',
  '07-performance/01-caches-and-false-sharing/',
  '08-capstone/01-designing-a-cache/',
].map((p) => `concurrency/${p}`), ...[
  '00-foundations/01-agents-and-when/',
  '01-models-cost/01-tokens-models-effort/',
  '03-cycle/01-the-cycle/',
  '04-verification/01-trust-but-verify/',
  '05-context/01-context-and-cache/',
  '06-delegation/01-subagents-and-routing/',
  '08-capstone/01-measure-your-practice/',
].map((p) => `agents/${p}`), 'chinese/00-pinyin/01-pinyin-tones/', ...[
  '00-getting-started/01-what-is-bsp/',
  '01-foundations/01-boot-process/',
  '02-yocto-basics/01-yocto-architecture/',
  '04-custom-image/01-bitbake-syntax/',
  '05-kernel/01-kernel-in-yocto/',
  '06-device-tree/01-device-tree-in-yocto/',
  '07-u-boot/01-u-boot-basics/',
  '08-bsp-layer/01-bsp-layer-and-machine/',
  '09-driver/01-kernel-modules-and-drivers/',
  '10-sdk-devtool-debug/01-overview/',
  '11-buildroot/01-buildroot-vs-yocto/',
  '12-advanced/01-ota-and-ab/',
  '12-advanced/04-secure-boot/',
  '00-getting-started/02-lab-host-setup/',
  '01-foundations/02-lab-cross-compile/',
  '01-foundations/03-lab-device-tree/',
  '02-yocto-basics/02-lab-first-image/',
  '02-yocto-basics/03-lab-explore-build/',
  '03-layer-recipe/01-lab-create-layer/',
  '03-layer-recipe/02-lab-recipe-hello/',
  '03-layer-recipe/03-lab-bbappend/',
  '04-custom-image/02-lab-custom-image/',
  '04-custom-image/03-lab-systemd-service/',
  '04-custom-image/04-lab-production/',
  '05-kernel/02-lab-kernel-config/',
  '05-kernel/03-lab-kernel-patch/',
  '06-device-tree/02-lab-read-real-dts/',
  '06-device-tree/03-lab-custom-dtb-qemu/',
  '07-u-boot/02-lab-build-u-boot/',
  '07-u-boot/03-lab-customize-u-boot/',
  '07-u-boot/04-lab-boot-linux-via-u-boot/',
  '08-bsp-layer/02-lab-custom-machine/',
  '08-bsp-layer/03-lab-raspberry-pi-4/',
  '09-driver/02-lab-first-module/',
  '09-driver/03-lab-platform-driver/',
  '10-sdk-devtool-debug/02-lab-sdk/',
  '10-sdk-devtool-debug/03-lab-devtool/',
  '10-sdk-devtool-debug/04-lab-debug/',
  '11-buildroot/02-lab-buildroot-qemu/',
  '11-buildroot/03-lab-br2-external/',
  '12-advanced/02-lab-ab-uboot/',
  '12-advanced/03-lab-rauc/',
  '12-advanced/05-lab-signed-fit/',
  '12-advanced/06-lab-boot-time/',
].map((p) => `bsp/${p}`));

test('diagrams: named, described, unique ids, markers resolve, drawn inside the frame', async ({ page }) => {
  test.setTimeout(120_000); // many pages
  const errors = collectErrors(page);
  for (const path of THEORY) {
    await page.goto(path);
    const figs = await page.evaluate(() =>
      [...document.querySelectorAll('figure.dg')].map((f) => {
        const svg = f.querySelector('svg')!;
        const title = document.getElementById(svg.getAttribute('aria-labelledby') ?? '')?.textContent ?? '';
        const desc = document.getElementById(svg.getAttribute('aria-describedby') ?? '')?.textContent ?? '';
        // Every url(#id) reference must point at an element on the page.
        const refs = [...svg.querySelectorAll('[marker-end],[marker-start]')].flatMap((e) =>
          ['marker-end', 'marker-start'].map((a) => e.getAttribute(a)).filter(Boolean),
        );
        const broken = refs.filter((r) => !document.getElementById(r!.slice(5, -1)));
        // Text that spills outside the viewBox is cut off.
        const vb = svg.viewBox.baseVal;
        // Items of a step-through animation (inside [data-k]) are placed by a transform; algo.spec.ts checks those.
        const spill = [...svg.querySelectorAll('text')]
          .filter((t) => !t.closest('[data-k]'))
          .map((t) => ({ t: t.textContent!.trim(), b: t.getBBox() }))
          .filter(({ b }) => b.width > 0 && (b.x < vb.x || b.y < vb.y || b.x + b.width > vb.x + vb.width || b.y + b.height > vb.y + vb.height))
          .map(({ t }) => t);
        return { title, desc, broken, spill };
      }),
    );
    expect(figs.length, `/${path} has diagrams`).toBeGreaterThan(0);
    for (const f of figs) {
      expect(f.title.length, `a diagram on /${path} has a title`).toBeGreaterThan(10);
      expect(f.desc.length, `"${f.title}" has a description`).toBeGreaterThan(40);
      expect(f.broken, `"${f.title}": arrow markers`).toEqual([]);
      expect(f.spill, `"${f.title}": text outside the drawing`).toEqual([]);
    }
    const ids = await page.evaluate(() => [...document.querySelectorAll('[id]')].map((e) => e.id));
    expect(ids.length, `/${path}: duplicate ids`).toBe(new Set(ids).size);
  }
  expect(errors).toEqual([]);
});

test('diagrams: a frame is a keyboard stop only when it scrolls', async ({ page }) => {
  const path = THEORY[1];
  await page.setViewportSize({ width: 1280, height: 800 });
  await page.goto(path);
  await expect(page.locator('.dg-frame[tabindex]')).toHaveCount(0);
  await page.setViewportSize({ width: 375, height: 800 });
  const frame = page.locator('.dg-frame').first();
  await expect(frame).toHaveAttribute('tabindex', '0');
  await expect(frame).toHaveAttribute('role', 'region');
  await frame.focus();
  await page.keyboard.press('ArrowRight');
  await expect.poll(() => frame.evaluate((e) => e.scrollLeft)).toBeGreaterThan(0);
});
