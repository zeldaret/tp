export function finalName(name: string, fallback: string): string {
  const trimmed = name.trim();

  return trimmed.length > 0 ? trimmed : fallback;
}
