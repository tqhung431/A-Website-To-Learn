import { test, expect } from '@playwright/test';
import { readFileSync, readdirSync, statSync } from 'node:fs';
import { join, relative, sep } from 'node:path';

/**
 * Quiz quality, checked on the built pages (dist/), so it sees exactly what a reader sees.
 *
 * A self-check question should not give its answer away by its shape. The Quiz component
 * shuffles the options, so the position is fine; the length is not: when the right option is
 * the only full sentence among short ones, a reader picks it without thinking. Two rules:
 *   - no single quiz has an answer more than 1.3x as long as every other option
 *     (short option sets, like "reg / status / compatible", are left alone);
 *   - in each track, the answer is the longest option in at most half of the quizzes.
 */

const DIST = join(process.cwd(), 'dist');

function htmlFiles(dir: string): string[] {
  return readdirSync(dir).flatMap((name) => {
    const p = join(dir, name);
    if (statSync(p).isDirectory()) return htmlFiles(p);
    return name === 'index.html' ? [p] : [];
  });
}

const text = (html: string) =>
  html
    .replace(/<[^>]+>/g, '')
    .replace(/&quot;/g, '"')
    .replace(/&#39;/g, "'")
    .replace(/&lt;/g, '<')
    .replace(/&gt;/g, '>')
    .replace(/&amp;/g, '&')
    .trim();

interface Quiz { page: string; track: string; answer: number; options: string[] }

function quizzes(): Quiz[] {
  const out: Quiz[] = [];
  for (const file of htmlFiles(DIST)) {
    const page = relative(DIST, file);
    const track = page.split(sep)[0];
    const html = readFileSync(file, 'utf8');
    for (const m of html.matchAll(/<div class="quiz not-content"[^>]*data-answer="(\d+)"[^>]*>([\s\S]*?)<\/ol>/g)) {
      const options: string[] = [];
      const idx: number[] = [];
      for (const b of m[2].matchAll(/data-idx="(\d+)"[^>]*>([\s\S]*?)<\/button>/g)) {
        idx.push(Number(b[1]));
        options[Number(b[1])] = text(b[2]);
      }
      expect(idx.slice().sort(), `${page}: option indexes`).toEqual(options.map((_, i) => i));
      out.push({ page, track, answer: Number(m[1]), options });
    }
  }
  return out;
}

test('every quiz has a valid answer and distinct options', () => {
  const all = quizzes();
  expect(all.length).toBeGreaterThan(400);
  for (const q of all) {
    expect(q.answer, `${q.page}: ${q.options[0]}`).toBeLessThan(q.options.length);
    expect(new Set(q.options).size, `${q.page}: duplicate options`).toBe(q.options.length);
  }
});

test('no quiz gives its answer away by length', () => {
  const bad = quizzes()
    .filter((q) => {
      const a = q.options[q.answer].length;
      const rest = Math.max(...q.options.filter((_, i) => i !== q.answer).map((o) => o.length));
      return a >= 20 && a > 1.3 * rest;
    })
    .map((q) => `${q.page}: "${q.options[q.answer]}"`);
  expect(bad).toEqual([]);
});

test('in each track the answer is the longest option in at most half of the quizzes', () => {
  const byTrack = new Map<string, { n: number; longest: number }>();
  for (const q of quizzes()) {
    const t = byTrack.get(q.track) ?? { n: 0, longest: 0 };
    const a = q.options[q.answer].length;
    t.n++;
    if (q.options.every((o, i) => i === q.answer || o.length < a)) t.longest++;
    byTrack.set(q.track, t);
  }
  const over = [...byTrack]
    .filter(([, t]) => t.n >= 10 && t.longest > t.n / 2)
    .map(([track, t]) => `${track}: ${t.longest}/${t.n}`);
  expect(over).toEqual([]);
});
