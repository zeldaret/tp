import { ENoteKind } from "@/types/updates";
import type { TNoteLine } from "@/types/updates";

export function noteLines(notes: string): TNoteLine[] {
  return notes
    .split("\n")
    .map((line) => line.trim())
    .filter(Boolean)
    .map((line) => {
      if (line.startsWith("#")) return { kind: ENoteKind.Heading, text: line.replace(/^#+\s*/, "") };
      if (line.startsWith("- ") || line.startsWith("* ")) return { kind: ENoteKind.Bullet, text: line.slice(2) };

      return { kind: ENoteKind.Text, text: line };
    });
}
