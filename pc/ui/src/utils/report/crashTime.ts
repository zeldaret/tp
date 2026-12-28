const minuteLength = 16;

export function crashTime(time: string): string {
  return time.slice(0, minuteLength).replace("T", " ");
}
