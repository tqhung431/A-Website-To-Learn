// Small geometry helpers for node-and-edge diagrams.

/** Shorten the segment (x1,y1)→(x2,y2) by r1 at the start and r2 at the end, so it meets circles of those radii. */
export function trim(x1: number, y1: number, x2: number, y2: number, r1: number, r2 = r1) {
  const dx = x2 - x1, dy = y2 - y1, d = Math.hypot(dx, dy) || 1;
  return {
    x1: x1 + (dx / d) * r1, y1: y1 + (dy / d) * r1,
    x2: x2 - (dx / d) * r2, y2: y2 - (dy / d) * r2,
  };
}
