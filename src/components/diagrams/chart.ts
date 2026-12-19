/** Small helpers for the charts in the diagrams: scales and SVG path strings, computed at build time. */

export type Scale = (v: number) => number;

/** Linear map from the data range [d0, d1] to the pixel range [r0, r1]. */
export const lin = (d0: number, d1: number, r0: number, r1: number): Scale => (v) =>
  r0 + ((v - d0) / (d1 - d0)) * (r1 - r0);

/** Log-10 map, for data spanning several orders of magnitude. */
export const log = (d0: number, d1: number, r0: number, r1: number): Scale => {
  const l = lin(Math.log10(d0), Math.log10(d1), r0, r1);
  return (v) => l(Math.log10(v));
};

/** "M x y L x y ..." through the points, rounded to 0.1 px. */
export const path = (pts: [number, number][]) =>
  pts.map(([x, y], i) => `${i ? 'L' : 'M'}${x.toFixed(1)} ${y.toFixed(1)}`).join(' ');

/** n + 1 evenly spaced values from a to b. */
export const steps = (a: number, b: number, n: number) => Array.from({ length: n + 1 }, (_, i) => a + ((b - a) * i) / n);

/** Vietnamese number format: comma as the decimal separator. */
export const vi = (v: number, digits = 0) => v.toFixed(digits).replace('.', ',');
