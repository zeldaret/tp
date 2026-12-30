import type { TCrashMod } from "@/types/report";

export function crashModNote({ canTurnOff }: TCrashMod): string {
  const advice = canTurnOff ? "Turn this mod off or update it" : "Update or remove this mod";

  return `${advice}, and tell its author. The game may be at fault too.`;
}
