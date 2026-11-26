import type { TSaveFile } from "@/types/saves";

export function usedSlots(file: TSaveFile): number {
  return file.slots.filter((slot) => !slot.empty).length;
}
