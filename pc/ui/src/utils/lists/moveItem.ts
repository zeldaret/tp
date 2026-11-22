export function moveItem<T>(list: readonly T[], from: number, to: number): T[] {
  if (from === to || from < 0 || from >= list.length || to < 0 || to >= list.length) return [...list];

  const next = [...list];
  const [item] = next.splice(from, 1);
  if (item === undefined) return [...list];

  next.splice(to, 0, item);

  return next;
}
