import type { TSaveFile } from "@/types/saves";

const reservedNames: ReadonlySet<string> = new Set([
  "con",
  "prn",
  "aux",
  "nul",
  ...[1, 2, 3, 4, 5, 6, 7, 8, 9].flatMap((port) => [`com${port}`, `lpt${port}`]),
]);

export function fileNameProblem(name: string, files: readonly TSaveFile[]): string | null {
  const wanted = name.trim().replace(/\.gci$/, "").toLowerCase();
  if (wanted.length === 0) return null;

  if (wanted.startsWith(".") || wanted.endsWith(".")) return "CANNOT START OR END WITH A DOT";
  if (reservedNames.has((wanted.split(".")[0] ?? "").trim())) return "NAME NOT ALLOWED";
  if (files.some((file) => file.id.toLowerCase() === wanted)) return "NAME ALREADY IN USE";

  return null;
}
