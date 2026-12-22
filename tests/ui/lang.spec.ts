import { expect, test, type Page } from '@playwright/test';
import phrases from '../../src/data/english-phrases.json' with { type: 'json' };
import { collectErrors } from './helpers';

/**
 * The language tracks (English daily phrase, Chinese drills). Speech is stubbed: the stub records
 * what the page asked to say, ends each utterance after 30 ms, and offers a fixed list of voices.
 * Speech recognition "hears" whatever the test puts in window.__heard.
 */
async function stubSpeech(page: Page) {
  await page.addInitScript(() => {
    const w = window as any;
    w.__spoken = [] as { text: string; lang: string; rate: number }[];
    w.__heard = '';
    const voices = [
      { name: 'Test Cantonese', lang: 'zh-HK', voiceURI: 'yue', localService: true, default: false },
      { name: 'Test Mandarin', lang: 'zh-CN', voiceURI: 'cmn', localService: true, default: false },
      { name: 'Test English', lang: 'en-US', voiceURI: 'en', localService: true, default: true },
    ];
    const synth = {
      speaking: false,
      getVoices: () => voices,
      addEventListener() {},
      cancel() {},
      speak(u: any) {
        w.__spoken.push({ text: u.text, lang: u.lang, rate: u.rate });
        setTimeout(() => u.onend?.(), 30);
      },
    };
    Object.defineProperty(window, 'speechSynthesis', { value: synth, configurable: true });
    class FakeRecognition {
      lang = '';
      onresult: any = null;
      onend: any = null;
      onerror: any = null;
      start() {
        setTimeout(() => {
          if (w.__heard) this.onresult?.({ results: [Object.assign([{ transcript: w.__heard }], { length: 1 })] });
          this.onend?.();
        }, 30);
      }
      stop() {}
      abort() {}
    }
    w.SpeechRecognition = FakeRecognition;
  });
}

const spoken = (page: Page) => page.evaluate(() => (window as any).__spoken as { text: string; lang: string }[]);

test.describe('English daily phrase', () => {
  test('day 1 on the start date, a new phrase each day, no future days', async ({ page }) => {
    const errors = collectErrors(page);
    await page.clock.setFixedTime(new Date(2026, 11, 22, 9, 0));
    await page.goto('english/today/');
    await expect(page.locator('.daily__no')).toHaveText('Ngày 1');
    await expect(page.locator('.phrase__en')).toContainText(phrases[0].phrase);
    await expect(page.locator('.daily__nav').last()).toHaveAttribute('aria-disabled', 'true');
    await expect(page.locator('.review')).toHaveCount(0); // nothing to review on day 1

    await page.clock.setFixedTime(new Date(2026, 11, 29, 23, 59));
    await page.goto('english/today/');
    await expect(page.locator('.daily__no')).toHaveText('Ngày 8');
    await expect(page.locator('.phrase__en')).toContainText(phrases[7].phrase);
    // Review: 1, 3 and 7 days ago.
    await expect(page.locator('.review__ago')).toHaveText(['1 ngày trước', '3 ngày trước', '7 ngày trước']);

    await page.locator('.daily__nav').first().click();
    await expect(page.locator('.daily__no')).toHaveText('Ngày 7');
    await expect(page.locator('.phrase__en')).toContainText(phrases[6].phrase);
    await page.goto('english/today/#ngay-99'); // a future day opens today instead
    await expect(page.locator('.daily__no')).toHaveText('Ngày 8');

    // Day 181 (20 June 2027) is the first phrase of the second batch.
    await page.clock.setFixedTime(new Date(2027, 5, 20, 8, 0));
    await page.goto('english/today/');
    await expect(page.locator('.daily__no')).toHaveText('Ngày 181');
    await expect(page.locator('.phrase__en')).toContainText(phrases[180].phrase);
    expect(errors).toEqual([]);
  });

  test('marking days done counts a streak, and your sentence is kept', async ({ page }) => {
    await page.clock.setFixedTime(new Date(2026, 11, 24, 10, 0));
    await page.goto('english/today/#ngay-2');
    await page.locator('.daily__done').click();
    await page.goto('english/today/');
    await page.locator('.daily__done').click();
    await expect(page.locator('.daily__done')).toHaveAttribute('aria-pressed', 'true');
    await expect(page.locator('.daily__streak strong')).toHaveText('2');
    await page.locator('.mine__text').fill('I need to meet the deadline.');
    await page.reload();
    await expect(page.locator('.mine__text')).toHaveValue('I need to meet the deadline.');
  });

  test('play and shadow buttons speak the example in English', async ({ page }) => {
    await stubSpeech(page);
    await page.clock.setFixedTime(new Date(2026, 11, 22, 9, 0));
    await page.goto('english/today/');
    const tools = page.locator('.phrase__ex .sp-tools').first();
    await tools.locator('.sp-play').click();
    await expect.poll(async () => (await spoken(page)).at(-1)).toMatchObject({ text: phrases[0].examples[0][0], lang: 'en-US' });
    await tools.locator('.sp-loop').click();
    await expect(tools.locator('.sp-status')).toContainText('Xong', { timeout: 10_000 });
    expect((await spoken(page)).filter((s) => s.text === phrases[0].examples[0][0]).length).toBeGreaterThanOrEqual(4);
  });

  test('the library shows only the days so far, unless asked', async ({ page }) => {
    await page.clock.setFixedTime(new Date(2026, 11, 24, 9, 0));
    await page.goto('english/library/');
    await expect(page.locator('.lib__list > li:visible')).toHaveCount(3);
    await page.locator('.lib__future input').check();
    await expect(page.locator('.lib__list > li:visible')).toHaveCount(phrases.length);
    await page.locator('.lib__q').fill('deadline');
    await expect(page.locator('.lib__list > li:visible').last()).toContainText('meet a deadline'); // newest first
  });
});

test.describe('Chinese drills', () => {
  test('the voice list leaves out Cantonese', async ({ page }) => {
    await stubSpeech(page);
    await page.goto('chinese/');
    const options = page.locator('.voicebar select').first().locator('option');
    await expect(options).toHaveText(['Test Mandarin (zh-CN)']);
  });

  test('role-play: the device says the other part, you say yours and get a score', async ({ page }) => {
    const errors = collectErrors(page);
    await stubSpeech(page);
    await page.goto('chinese/01-greetings/02-practice/');
    const dlg = page.locator('.dlg').first();
    await dlg.locator('.dlg__role[data-role="0"]').click();
    // Line 1 is the colleague's: spoken by the device. Line 2 is yours: only the Vietnamese shows.
    const mine = dlg.locator('.dl').nth(1);
    await expect(mine).toHaveClass(/is-current/);
    await expect(mine.locator('.dl__zh')).toBeHidden();
    await expect(mine.locator('.dl__vi')).toBeVisible();
    expect((await spoken(page))[0]).toMatchObject({ text: '您好！我是李华，新同事。', lang: 'zh-CN' });

    await page.evaluate(() => ((window as any).__heard = '你好我叫阮明认识你很高兴'));
    await mine.locator('button[data-k="mic"]').click();
    await expect(mine.locator('.sp-check__v')).toContainText('100 %');
    await expect(mine.locator('.dl__zh')).toBeVisible(); // revealed after the try
    await mine.locator('button[data-k="next"]').click();
    await expect(dlg.locator('.dl').nth(3)).toHaveClass(/is-current/); // the colleague spoke line 3
    expect(errors).toEqual([]);
  });

  test('a partly right answer underlines what was missed', async ({ page }) => {
    await stubSpeech(page);
    await page.goto('chinese/01-greetings/02-practice/');
    const item = page.locator('.sayit li').nth(3); // 我是越南人。
    await page.evaluate(() => ((window as any).__heard = '我是中国人'));
    await item.locator('.sayit__mic').click();
    await expect(item.locator('.sp-check .miss')).toHaveText(['越', '南']);
    await expect(item.locator('.sayit__ans')).toBeVisible();
  });

  test('word order drill: right order is accepted, wrong order is not', async ({ page }) => {
    await page.goto('chinese/01-greetings/02-practice/');
    const box = page.locator('.build').first(); // 我 是 越南 人
    for (const w of ['人', '是', '越南', '我']) await box.locator('.build__pool .chipbtn', { hasText: w }).click();
    await box.locator('.build__check').click();
    await expect(box).toHaveClass(/is-wrong/);
    await box.locator('.build__reset').click();
    for (const w of ['我', '是', '越南', '人']) await box.locator('.build__pool .chipbtn', { hasText: w }).click();
    await box.locator('.build__check').click();
    await expect(box).toHaveClass(/is-right/);
  });

  test('tone drill: plays a syllable and checks the chosen tone', async ({ page }) => {
    await stubSpeech(page);
    await page.goto('chinese/00-pinyin/02-tone-practice/');
    const drill = page.locator('.tones');
    await drill.locator('.tones__play').click();
    await expect.poll(async () => (await spoken(page)).length).toBe(1);
    const said = (await spoken(page))[0].text;
    const items: [string, string, number][] = JSON.parse((await drill.getAttribute('data-items'))!);
    const tone = items.find(([c]) => c === said)![2];
    await drill.locator(`.tones__opt[data-t="${tone}"]`).click();
    await expect(drill.locator('.tones__score')).toHaveText('1 / 1');
    await expect(drill.locator('.tones__fb')).toContainText('Đúng');
  });
});
