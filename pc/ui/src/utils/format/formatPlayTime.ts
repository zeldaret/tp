import { padTwoDigits } from "./padTwoDigits";

export function formatPlayTime(hours: number): string {
  const whole = Math.floor(hours);
  const minutes = Math.min(59, Math.round((hours - whole) * 60));

  return `${whole}:${padTwoDigits(minutes)}`;
}
