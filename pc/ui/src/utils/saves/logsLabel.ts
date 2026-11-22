import type { TSaveFile } from "@/types/saves";
import { usedSlots } from "./usedSlots";

export function logsLabel(file: TSaveFile): string {
  return `${usedSlots(file)} OF ${file.slots.length} LOGS`;
}
