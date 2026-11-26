import type { TSaveFile, TSaveSlot } from "@/types/saves";

export function newestSlot(files: readonly TSaveFile[]): TSaveSlot | null {
  let latest: TSaveSlot | null = null;
  for (const file of files) {
    for (const slot of file.slots) {
      if (slot.empty) continue;

      if (!latest || (slot.lastPlayedISO ?? "") > (latest.lastPlayedISO ?? "")) latest = slot;
    }
  }

  return latest;
}
