import type { TCrashMod } from "@/types/report";

export function crashModQuestion({ name, starting }: TCrashMod): string {
  return `This happened while ${name} was ${starting ? "starting" : "running"}`;
}
