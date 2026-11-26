import { ESetupStep } from "@/types/setup";
import type { TSetupProgress, TSetupState } from "@/types/setup";

export function setupProgress({ step, done, total }: TSetupState): TSetupProgress {
  if (step === ESetupStep.Converting) return { value: null, label: "Converting game files" };
  if (step === ESetupStep.Done) return { value: 1, label: "Ready" };
  if (total <= 0) return { value: 0, label: "Inspecting disc image" };

  return { value: done / total, label: `Extracting files ${done} / ${total}` };
}
