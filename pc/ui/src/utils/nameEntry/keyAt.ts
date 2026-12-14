import type { TNameKey } from "@/types/nameEntry";

export function keyAt(row: readonly TNameKey[], center: number): number {
  let end = 0;
  for (let column = 0; column < row.length; column++) {
    end += row[column]?.span ?? 0;
    if (center < end) return column;
  }

  return Math.max(0, row.length - 1);
}
