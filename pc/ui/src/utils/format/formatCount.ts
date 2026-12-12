export function formatCount(count: number): string {
  if (count < 1000) return String(count);
  if (count < 1000000) return `${(count / 1000).toFixed(count < 10000 ? 1 : 0).replace(/\.0$/, "")}k`;

  return `${(count / 1000000).toFixed(1).replace(/\.0$/, "")}M`;
}
