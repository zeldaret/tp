export function matchesSearch(query: string, texts: readonly string[]): boolean {
  const search = query.trim().toLowerCase();
  if (!search) return true;

  return texts.some((text) => text.toLowerCase().includes(search));
}
