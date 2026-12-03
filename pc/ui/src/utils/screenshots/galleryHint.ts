export function galleryHint(count: number, page: number, pages: number): string {
  const label = count === 1 ? "1 screenshot" : `${count} screenshots`;

  return pages > 1 ? `${label}   ·   Page ${page + 1} of ${pages}` : label;
}
