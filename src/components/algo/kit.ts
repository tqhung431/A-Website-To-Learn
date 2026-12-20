// Helpers for writing Stepper animations: record steps against a running state.
export type St = { x?: number; y?: number; s?: string; t?: string };
export interface Step { line: number; note: string; set?: Record<string, St> }

/**
 * Build `init` and `steps` for <Stepper>. def() declares an item's first state; step() adds a step that
 * changes only the keys it names. By default a step first clears the 'act' look the step before gave,
 * so "what changed now" is always the only thing highlighted; pass keep=true to leave it.
 */
export class Rec {
  init: Record<string, St> = {};
  steps: Step[] = [];
  cur: Record<string, St> = {};
  def(k: string, st: St) { this.init[k] = { ...st }; this.cur[k] = { ...st }; return this; }
  step(line: number, note: string, set: Record<string, St> = {}, keep = false) {
    const out: Record<string, St> = {};
    if (!keep) for (const [k, v] of Object.entries(this.cur)) if (v.s === 'act' && set[k]?.s === undefined) out[k] = { s: '' };
    for (const [k, v] of Object.entries(set)) out[k] = { ...out[k], ...v };
    for (const [k, v] of Object.entries(out)) this.cur[k] = { ...this.cur[k], ...v };
    this.steps.push({ line, note, set: out });
    return this;
  }
}

/** A line from circle (x1, y1) to circle (x2, y2), both of radius r, so an arrow ends on the rim. */
export function rim(a: [number, number], b: [number, number], r1: number, r2 = r1) {
  const dx = b[0] - a[0], dy = b[1] - a[1], d = Math.hypot(dx, dy);
  return {
    x1: +(a[0] + (dx / d) * r1).toFixed(1), y1: +(a[1] + (dy / d) * r1).toFixed(1),
    x2: +(b[0] - (dx / d) * (r2 + 3)).toFixed(1), y2: +(b[1] - (dy / d) * (r2 + 3)).toFixed(1),
  };
}
