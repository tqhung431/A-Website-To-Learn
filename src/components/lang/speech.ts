/**
 * Client-side speech kit for the language tracks. Everything runs in the browser:
 * - text-to-speech with the Web Speech API (the device's own voices, no audio files);
 * - recording yourself with MediaRecorder, to compare with the model;
 * - an optional pronunciation check with SpeechRecognition where the browser has it.
 *
 * Markup it enhances (see enhance()):
 *   <button data-say="text" data-lang="zh-CN">…</button>      a play button
 *   <div class="sp-tools" data-text="…" data-lang="en-US"></div> full shadowing toolbar
 *   <div class="voicebar" data-lang="en-US"></div>              voice and speed settings
 */

export type Lang = 'en-US' | 'zh-CN';

const PREFIX = 'lang-lab';
const family = (lang: string) => lang.slice(0, 2).toLowerCase();
const store = {
  get(k: string) { try { return localStorage.getItem(`${PREFIX}:${k}`); } catch { return null; } },
  set(k: string, v: string) { try { localStorage.setItem(`${PREFIX}:${k}`, v); } catch { /* private mode */ } },
};

export const synth: SpeechSynthesis | undefined = typeof speechSynthesis === 'undefined' ? undefined : speechSynthesis;

/** Voices load asynchronously in Chrome; wait for them once (at most ~1.5 s). */
let voicesReady: Promise<SpeechSynthesisVoice[]> | undefined;
export function voices(): Promise<SpeechSynthesisVoice[]> {
  if (!synth) return Promise.resolve([]);
  voicesReady ??= new Promise((resolve) => {
    const now = synth.getVoices();
    if (now.length) return resolve(now);
    const done = () => resolve(synth.getVoices());
    synth.addEventListener('voiceschanged', done, { once: true });
    setTimeout(done, 1500);
  });
  return voicesReady;
}

/** Voices usable for a language. Cantonese (zh-HK, yue) is not Mandarin, so it is left out. */
export function voicesFor(all: SpeechSynthesisVoice[], lang: string) {
  const f = family(lang);
  return all.filter((v) => {
    const l = v.lang.replace('_', '-').toLowerCase();
    if (!l.startsWith(f)) return false;
    if (f === 'zh' && (l.includes('hk') || l.includes('yue') || /cantonese|粤|粵/i.test(v.name))) return false;
    return true;
  });
}

/** Rank voices: the exact locale first, then the natural-sounding ones most devices ship. */
function score(v: SpeechSynthesisVoice, lang: string) {
  let s = 0;
  const l = v.lang.replace('_', '-').toLowerCase();
  if (l === lang.toLowerCase()) s += 50;
  if (/natural|neural|premium|enhanced|online/i.test(v.name)) s += 30;
  if (/google|siri|samantha|aria|jenny|guy|tingting|xiaoxiao|yunxi|meijia|普通话/i.test(v.name)) s += 20;
  if (v.localService) s += 2;
  if (/espeak|compact|novelty|whisper|bad news|bells|zarvox|trinoids|albert|bahh|boing|bubbles|cellos|jester|organ|superstar/i.test(v.name)) s -= 60;
  return s;
}

export async function pickVoice(lang: string): Promise<SpeechSynthesisVoice | undefined> {
  const list = voicesFor(await voices(), lang);
  const saved = store.get(`voice:${family(lang)}`);
  return list.find((v) => v.voiceURI === saved) ?? [...list].sort((a, b) => score(b, lang) - score(a, lang))[0];
}

export const getRate = (lang: string) => Number(store.get(`rate:${family(lang)}`) ?? (family(lang) === 'zh' ? 0.85 : 0.95));
export const setRate = (lang: string, r: number) => store.set(`rate:${family(lang)}`, String(r));

/** Speak and resolve when done (or stopped). `factor` scales the saved rate, e.g. 0.7 for "slow". */
export async function speak(text: string, lang: string, factor = 1): Promise<number> {
  if (!synth) return 0;
  const voice = await pickVoice(lang);
  synth.cancel();
  const u = new SpeechSynthesisUtterance(text);
  u.lang = voice?.lang ?? lang;
  // A voice object the engine does not accept must not stop the speech: fall back to the language.
  try { if (voice) u.voice = voice; } catch { /* keep u.lang */ }
  u.rate = Math.min(2, Math.max(0.3, getRate(lang) * factor));
  const t0 = performance.now();
  return new Promise((resolve) => {
    let finished = false;
    const end = () => { if (!finished) { finished = true; resolve(performance.now() - t0); } };
    u.onend = end;
    u.onerror = end;
    // Some engines never fire onend: give up after a generous estimate of the duration.
    setTimeout(end, 2500 + text.length * 180 / u.rate);
    // Chrome sometimes drops an utterance queued right after cancel(); a tick avoids it.
    setTimeout(() => synth.speak(u), 30);
  });
}

export const stopSpeaking = () => synth?.cancel();
const sleep = (ms: number) => new Promise((r) => setTimeout(r, ms));

/* ---------- comparing what was said with the target ---------- */

const DIGITS = '零一二三四五六七八九';
function numToHan(n: number): string {
  if (n < 10) return DIGITS[n];
  if (n < 20) return '十' + (n % 10 ? DIGITS[n % 10] : '');
  if (n < 100) return DIGITS[Math.floor(n / 10)] + '十' + (n % 10 ? DIGITS[n % 10] : '');
  return String(n).split('').map((d) => DIGITS[+d]).join('');
}

/** Split into comparable units: words for English, characters for Chinese. */
export function tokens(text: string, lang: string): string[] {
  if (family(lang) === 'zh') {
    const t = text.replace(/\d+/g, (d) => numToHan(Number(d)));
    return [...t].filter((c) => /\p{Script=Han}/u.test(c));
  }
  return text
    .toLowerCase()
    .replace(/[’‘]/g, "'")
    .replace(/[^a-z0-9' -]+/g, ' ')
    .split(/[\s-]+/)
    .map((w) => w.replace(/^'+|'+$/g, ''))
    .filter(Boolean);
}

/** Longest common subsequence: which target units were heard, in order. */
export function compare(target: string, heard: string, lang: string) {
  const a = tokens(target, lang);
  const b = tokens(heard, lang);
  const dp = Array.from({ length: a.length + 1 }, () => new Array<number>(b.length + 1).fill(0));
  for (let i = a.length - 1; i >= 0; i--)
    for (let j = b.length - 1; j >= 0; j--)
      dp[i][j] = a[i] === b[j] ? dp[i + 1][j + 1] + 1 : Math.max(dp[i + 1][j], dp[i][j + 1]);
  const hit = new Array<boolean>(a.length).fill(false);
  for (let i = 0, j = 0; i < a.length && j < b.length; ) {
    if (a[i] === b[j]) { hit[i] = true; i++; j++; }
    else if (dp[i + 1][j] >= dp[i][j + 1]) i++;
    else j++;
  }
  const n = hit.filter(Boolean).length;
  return { units: a, hit, score: a.length ? n / a.length : 0 };
}

type Recognition = {
  lang: string; interimResults: boolean; maxAlternatives: number; continuous: boolean;
  start(): void; stop(): void; abort(): void;
  onresult: ((e: any) => void) | null; onerror: ((e: any) => void) | null; onend: (() => void) | null;
};
const RecognitionCtor: (new () => Recognition) | undefined =
  typeof window === 'undefined' ? undefined : (window as any).SpeechRecognition ?? (window as any).webkitSpeechRecognition;
export const canRecognize = () => !!RecognitionCtor;

/** Listen once; resolves with the alternatives the recogniser heard (empty on error or silence). */
export function listen(lang: string): { done: Promise<string[]>; stop: () => void } {
  if (!RecognitionCtor) return { done: Promise.resolve([]), stop() {} };
  const r = new RecognitionCtor();
  r.lang = lang;
  r.interimResults = false;
  r.maxAlternatives = 4;
  r.continuous = false;
  const done = new Promise<string[]>((resolve) => {
    let out: string[] = [];
    r.onresult = (e) => {
      const res = e.results[0];
      out = Array.from({ length: res.length }, (_, i) => res[i].transcript as string);
    };
    r.onerror = () => resolve(out);
    r.onend = () => resolve(out);
  });
  r.start();
  return { done, stop: () => r.stop() };
}

/** Best match among the recogniser's alternatives and every accepted answer. */
export function bestMatch(accepted: string[], heard: string[], lang: string) {
  let best = { ...compare(accepted[0], '', lang), heard: '', target: accepted[0] };
  for (const t of accepted)
    for (const h of heard) {
      const c = compare(t, h, lang);
      if (c.score > best.score) best = { ...c, heard: h, target: t };
    }
  return best;
}

/* ---------- recording yourself ---------- */

export const canRecord = () => typeof MediaRecorder !== 'undefined' && !!navigator.mediaDevices?.getUserMedia;

export async function record(): Promise<{ stop: () => Promise<string> }> {
  const stream = await navigator.mediaDevices.getUserMedia({ audio: true });
  const rec = new MediaRecorder(stream);
  const chunks: Blob[] = [];
  rec.ondataavailable = (e) => chunks.push(e.data);
  rec.start();
  return {
    stop: () =>
      new Promise((resolve) => {
        rec.onstop = () => {
          stream.getTracks().forEach((t) => t.stop());
          resolve(URL.createObjectURL(new Blob(chunks, { type: rec.mimeType || 'audio/webm' })));
        };
        rec.stop();
      }),
  };
}

export const playUrl = (url: string) =>
  new Promise<void>((resolve) => {
    const a = new Audio(url);
    a.onended = () => resolve();
    a.onerror = () => resolve();
    a.play().catch(() => resolve());
  });

/* ---------- UI ---------- */

export const ICON = {
  play: '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M4 2.5v11l9-5.5z" fill="currentColor"/></svg>',
  slow: '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M3 3v10l5-5zM9 3v10l5-5z" fill="currentColor" opacity=".55"/></svg>',
  loop: '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M3 7a4 4 0 0 1 7-2.6V3h1.5v4h-4V5.5h1.6A2.5 2.5 0 0 0 4.5 7zm10 2a4 4 0 0 1-7 2.6V13H4.5V9h4v1.5H6.9A2.5 2.5 0 0 0 11.5 9z" fill="currentColor"/></svg>',
  mic: '<svg viewBox="0 0 16 16" aria-hidden="true"><rect x="5.5" y="1.5" width="5" height="8" rx="2.5" fill="currentColor"/><path d="M3.5 7.5a4.5 4.5 0 0 0 9 0M8 12v2.5" stroke="currentColor" stroke-width="1.4" fill="none"/></svg>',
  rec: '<svg viewBox="0 0 16 16" aria-hidden="true"><circle cx="8" cy="8" r="5" fill="currentColor"/></svg>',
  stop: '<svg viewBox="0 0 16 16" aria-hidden="true"><rect x="3.5" y="3.5" width="9" height="9" rx="1.5" fill="currentColor"/></svg>',
  me: '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M2 6h3l4-3v10l-4-3H2z" fill="currentColor"/><path d="M11 5.5a3.5 3.5 0 0 1 0 5" stroke="currentColor" stroke-width="1.4" fill="none"/></svg>',
};

const btn = (cls: string, icon: string, label: string, title = label) => {
  const b = document.createElement('button');
  b.type = 'button';
  b.className = `sp-btn ${cls}`;
  b.title = title;
  b.innerHTML = `${icon}<span>${label}</span>`;
  return b;
};

/** One thing plays at a time on the page: starting anything stops the rest. */
let stopCurrent: (() => void) | undefined;
function claim(stop: () => void) {
  stopCurrent?.();
  stopCurrent = stop;
}

function mountSay(b: HTMLElement) {
  b.addEventListener('click', async () => {
    claim(() => { stopSpeaking(); b.classList.remove('is-playing'); });
    b.classList.add('is-playing');
    await speak(b.dataset.say!, b.dataset.lang || 'en-US', Number(b.dataset.factor || 1));
    b.classList.remove('is-playing');
  });
}

/** Render the result of a pronunciation check into `out`. */
export function showCheck(out: HTMLElement, res: ReturnType<typeof bestMatch>, lang: string) {
  const zh = family(lang) === 'zh';
  const pct = Math.round(res.score * 100);
  const verdict = !res.heard ? 'Không nghe được gì — thử lại, nói to và gần micro hơn.'
    : pct >= 90 ? 'Rất tốt!' : pct >= 70 ? 'Khá ổn — xem các chữ gạch chân rồi thử lại.' : 'Chưa khớp — nghe mẫu chậm rồi thử lại.';
  const units = res.units.map((u, i) => `<span class="${res.hit[i] ? 'ok' : 'miss'}">${u}</span>`).join(zh ? '' : ' ');
  out.hidden = false;
  out.className = `sp-check ${pct >= 90 ? 'good' : pct >= 70 ? 'mid' : 'low'}`;
  out.innerHTML =
    `<p class="sp-check__v"><strong>${res.heard ? pct + ' %' : '—'}</strong> ${verdict}</p>` +
    (res.heard ? `<p class="sp-check__u" lang="${lang}">${units}</p><p class="sp-check__h">Máy nghe được: <span lang="${lang}">“${res.heard}”</span></p>` : '');
}

/**
 * The full shadowing toolbar for one sentence:
 * play · slow · shadow ×3 (play, then a pause as long as the sentence for you to repeat)
 * · record yourself and compare · check with speech recognition (if the browser has it).
 */
function mountTools(box: HTMLElement) {
  const text = box.dataset.text!;
  const lang = box.dataset.lang || 'en-US';
  const reps = Number(box.dataset.reps || 3);
  const status = document.createElement('span');
  status.className = 'sp-status';
  status.setAttribute('aria-live', 'polite');
  const out = document.createElement('div');
  out.hidden = true;

  const play = btn('sp-play', ICON.play, 'Nghe');
  const slow = btn('sp-slow', ICON.slow, 'Chậm', 'Nghe chậm (0,7×)');
  const loop = btn('sp-loop', ICON.loop, `Shadow ×${reps}`, `Nghe rồi nhại lại, ${reps} lượt`);
  box.append(play, slow, loop);

  let cancelled = false;
  const reset = () => {
    cancelled = true;
    stopSpeaking();
    box.querySelectorAll('.is-playing').forEach((e) => e.classList.remove('is-playing'));
    status.textContent = '';
    box.classList.remove('your-turn');
  };

  const run = async (b: HTMLElement, f: number) => {
    claim(reset);
    cancelled = false;
    b.classList.add('is-playing');
    await speak(text, lang, f);
    b.classList.remove('is-playing');
  };
  play.addEventListener('click', () => run(play, 1));
  slow.addEventListener('click', () => run(slow, 0.7));
  loop.addEventListener('click', async () => {
    if (loop.classList.contains('is-playing')) return reset();
    claim(reset);
    cancelled = false;
    loop.classList.add('is-playing');
    for (let i = 1; i <= reps && !cancelled; i++) {
      status.textContent = `Lượt ${i}/${reps}: nghe…`;
      const ms = await speak(text, lang, i === 1 ? 0.85 : 1);
      if (cancelled) break;
      status.textContent = `Lượt ${i}/${reps}: đến lượt bạn — nói theo!`;
      box.classList.add('your-turn');
      await sleep(Math.max(1500, ms * 1.15 + 500));
      box.classList.remove('your-turn');
    }
    if (!cancelled) status.textContent = 'Xong. Ghi âm để so sánh với giọng mẫu.';
    loop.classList.remove('is-playing');
  });

  if (canRecord()) {
    const recB = btn('sp-rec', ICON.rec, 'Ghi âm', 'Ghi âm giọng bạn');
    const mine = btn('sp-mine', ICON.me, 'So sánh', 'Nghe mẫu rồi nghe lại giọng bạn');
    mine.hidden = true;
    let url = '';
    let session: Awaited<ReturnType<typeof record>> | undefined;
    recB.addEventListener('click', async () => {
      if (session) {
        url = await session.stop();
        session = undefined;
        recB.classList.remove('is-recording');
        recB.innerHTML = `${ICON.rec}<span>Ghi lại</span>`;
        mine.hidden = false;
        status.textContent = 'Đã ghi. Bấm "So sánh" để nghe mẫu, rồi nghe bạn.';
        return;
      }
      claim(reset);
      try {
        session = await record();
        recB.classList.add('is-recording');
        recB.innerHTML = `${ICON.stop}<span>Dừng</span>`;
        status.textContent = 'Đang ghi… nói câu mẫu, xong bấm Dừng.';
      } catch {
        status.textContent = 'Không mở được micro — kiểm tra quyền micro của trình duyệt.';
      }
    });
    mine.addEventListener('click', async () => {
      claim(reset);
      cancelled = false;
      mine.classList.add('is-playing');
      status.textContent = 'Mẫu…';
      await speak(text, lang);
      if (!cancelled) { status.textContent = 'Bạn…'; await playUrl(url); }
      status.textContent = '';
      mine.classList.remove('is-playing');
    });
    box.append(recB, mine);
  }

  if (canRecognize()) {
    const check = btn('sp-checkbtn', ICON.mic, 'Chấm phát âm', 'Nói câu này; máy nghe và so với câu mẫu');
    check.addEventListener('click', async () => {
      claim(reset);
      check.classList.add('is-recording');
      status.textContent = 'Đang nghe… nói cả câu.';
      const heard = await listen(lang).done;
      check.classList.remove('is-recording');
      status.textContent = '';
      showCheck(out, bestMatch([text], heard, lang), lang);
    });
    box.append(check);
  }
  box.append(status);
  box.after(out);
}

/** Voice picker and speed for one language; also warns when the device has no voice for it. */
async function mountVoiceBar(bar: HTMLElement) {
  const lang = bar.dataset.lang || 'en-US';
  const zh = family(lang) === 'zh';
  const name = zh ? 'tiếng Trung (普通话)' : 'tiếng Anh';
  if (!synth) {
    bar.innerHTML = `<p class="voicebar__warn">Trình duyệt này không đọc được văn bản thành tiếng. Dùng Chrome, Edge hoặc Safari bản mới.</p>`;
    return;
  }
  const list = voicesFor(await voices(), lang);
  const current = await pickVoice(lang);
  const rate = getRate(lang);
  bar.innerHTML = `
    <span class="voicebar__k">Giọng ${name}</span>
    <select class="voicebar__voice" aria-label="Chọn giọng ${name}">${
      list.length
        ? list
            .sort((a, b) => score(b, lang) - score(a, lang))
            .map((v) => `<option value="${v.voiceURI}"${v === current ? ' selected' : ''}>${v.name} (${v.lang})</option>`)
            .join('')
        : '<option value="">Giọng mặc định</option>'
    }</select>
    <label class="voicebar__rate"><span>Tốc độ</span>
      <input type="range" min="0.5" max="1.2" step="0.05" value="${rate}" aria-label="Tốc độ đọc">
      <output>${rate.toFixed(2)}×</output></label>
    <button type="button" class="sp-btn voicebar__test">${ICON.play}<span>Thử</span></button>
    ${
      list.length
        ? ''
        : `<p class="voicebar__warn">Thiết bị chưa có giọng ${name}: máy có thể đọc sai hoặc im lặng. Xem mục “Cài giọng đọc” ở trang tổng quan.</p>`
    }`;
  const sel = bar.querySelector('select')!;
  sel.addEventListener('change', () => store.set(`voice:${family(lang)}`, sel.value));
  const range = bar.querySelector<HTMLInputElement>('input[type=range]')!;
  const outp = bar.querySelector('output')!;
  range.addEventListener('input', () => {
    setRate(lang, Number(range.value));
    outp.textContent = `${Number(range.value).toFixed(2)}×`;
  });
  bar.querySelector('.voicebar__test')!.addEventListener('click', () =>
    speak(zh ? '你好！我们开始练习吧。' : "Hi! Let's start today's practice.", lang),
  );
}

/** Enhance every speech element under `root` once. Safe to call again after rendering. */
export function enhance(root: ParentNode = document) {
  for (const el of root.querySelectorAll<HTMLElement>('[data-say]:not([data-sp])')) { el.dataset.sp = '1'; mountSay(el); }
  for (const el of root.querySelectorAll<HTMLElement>('.sp-tools:not([data-sp])')) { el.dataset.sp = '1'; mountTools(el); }
  for (const el of root.querySelectorAll<HTMLElement>('.voicebar:not([data-sp])')) { el.dataset.sp = '1'; void mountVoiceBar(el); }
}

/** Stop audio when leaving the page (Safari keeps speaking otherwise). */
if (typeof window !== 'undefined') window.addEventListener('pagehide', () => stopSpeaking());
