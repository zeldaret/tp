import { EBugCategory } from "@/types/report";
import type { TBugCategory } from "@/types/report";

export const bugCategories: readonly TBugCategory[] = [
  { key: EBugCategory.Graphics, label: "Graphics" },
  { key: EBugCategory.Gameplay, label: "Gameplay" },
  { key: EBugCategory.Audio, label: "Audio" },
  { key: EBugCategory.Controls, label: "Controls" },
  { key: EBugCategory.Freeze, label: "Crash or Freeze" },
  { key: EBugCategory.Other, label: "Other" },
];
