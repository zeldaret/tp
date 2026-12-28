export function joinFacts(facts: readonly (string | null | undefined)[]): string {
  return facts.filter(Boolean).join("  ·  ");
}
