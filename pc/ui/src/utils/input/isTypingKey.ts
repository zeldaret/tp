export function isTypingKey(event: KeyboardEvent): boolean {
  const target = event.target as Element | null;

  return event.key.length === 1 && target?.localName === "input";
}
