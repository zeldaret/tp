import type { TNameKey } from "@/types/nameEntry";

export function keyOffset(row: readonly TNameKey[], column: number): number {
  return row.slice(0, column).reduce((total, key) => total + key.span, 0);
}
