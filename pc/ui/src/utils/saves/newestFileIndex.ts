import type { TSaveFile } from "@/types/saves";
import { newestSlot } from "./newestSlot";

export function newestFileIndex(files: readonly TSaveFile[]): number {
  const slot = newestSlot(files);
  if (!slot) return 0;

  return Math.max(0, files.findIndex((file) => file.slots.includes(slot)));
}
