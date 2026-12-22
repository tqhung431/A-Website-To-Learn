/**
 * The English daily phrase list. Day 1 is START; day n shows phrases[(n - 1) % length],
 * so everyone sees the same phrase on the same date. Add new phrases at the END of the JSON
 * file only: inserting in the middle would shift every later day.
 */
import data from '../../data/english-phrases.json';

export interface Phrase {
  id: string;
  phrase: string;
  /** How it is built, e.g. "run out of + N". */
  pattern?: string;
  kind: 'collocation' | 'phrasal verb' | 'idiom' | 'expression';
  tag: string;
  vi: string;
  note: string;
  /** A common wrong version Vietnamese speakers say. */
  wrong?: string;
  examples: [string, string][];
}

export const START = '2026-12-22';
export const phrases = data as Phrase[];

export const TAGS: Record<string, string> = {
  work: 'Công việc',
  meeting: 'Họp',
  email: 'Email & chat',
  tech: 'Kỹ thuật',
  daily: 'Đời sống',
  social: 'Giao tiếp',
  opinion: 'Ý kiến',
  feeling: 'Cảm xúc',
  time: 'Thời gian',
  money: 'Tiền',
  travel: 'Đi lại',
  health: 'Sức khoẻ',
};

export const KIND_VI: Record<Phrase['kind'], string> = {
  collocation: 'Collocation',
  'phrasal verb': 'Phrasal verb',
  idiom: 'Thành ngữ',
  expression: 'Câu nói hay dùng',
};

/** Days between two calendar dates (yyyy-mm-dd), ignoring time zones. */
export const dayDiff = (a: string, b: string) => {
  const [y1, m1, d1] = a.split('-').map(Number);
  const [y2, m2, d2] = b.split('-').map(Number);
  return Math.round((Date.UTC(y2, m2 - 1, d2) - Date.UTC(y1, m1 - 1, d1)) / 86400000);
};
