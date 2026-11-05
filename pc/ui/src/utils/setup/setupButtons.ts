import { ESetupAction, ESetupStep } from "@/types/setup";
import type { TSetupButton, TSetupState } from "@/types/setup";

const quit: TSetupButton = { action: ESetupAction.Quit, label: "Quit", danger: true };

export function setupButtons({ step, path }: TSetupState): readonly TSetupButton[] {
  if (step === ESetupStep.Pick) {
    return [
      { action: ESetupAction.Browse, label: "Browse" },
      { action: ESetupAction.Extract, label: "Extract", disabled: !path },
      quit,
    ];
  }
  if (step === ESetupStep.Error) {
    return [
      { action: ESetupAction.Browse, label: "Browse" },
      { action: ESetupAction.Retry, label: "Retry", disabled: !path },
      quit,
    ];
  }
  if (step === ESetupStep.Done) return [{ action: ESetupAction.Continue, label: "Continue" }];

  return [];
}
