import { padTwoDigits } from "./padTwoDigits";

export function formatDuration(minutes: number): string {
  return `${Math.floor(minutes / 60)}H ${padTwoDigits(minutes % 60)}M`;
}
