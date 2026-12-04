const monthNames = ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"];

export function formatReleaseDate(published: string): string {
  const [year, month, day] = published.slice(0, 10).split("-").map(Number);
  if (!year || !month || !day) return "";

  return `${monthNames[month - 1]} ${day}, ${year}`;
}
