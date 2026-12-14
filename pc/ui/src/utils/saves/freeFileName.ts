import type { TSaveFile } from "@/types/saves";

const baseFileName = "gczelda2";

export function freeFileName(files: readonly TSaveFile[]): string {
  const taken = new Set(files.map((file) => file.id.toLowerCase()));
  if (!taken.has(baseFileName)) return baseFileName;

  let number = 2;
  while (taken.has(`${baseFileName}_${number}`)) number++;

  return `${baseFileName}_${number}`;
}
