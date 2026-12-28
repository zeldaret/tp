import { ESetupAction, ESetupStep } from "@/types/setup";
import type { TSetupButton, TSetupState } from "@/types/setup";

const quit: TSetupButton = { action: ESetupAction.Quit, label: "Quit", danger: true };

export function setupButtons({ step, path, isFolder }: TSetupState): readonly TSetupButton[] {
  if (step === ESetupStep.Pick) {
    return [
      { action: ESetupAction.Browse, label: "Browse Disc" },
      { action: ESetupAction.BrowseFolder, label: "Browse Folder" },
      quit,
    ];
  }
  if (step === ESetupStep.ChooseMode) {
    if (isFolder) {
      return [
        { action: ESetupAction.ModeExtractedSwapped, label: "Swap Statically", disabled: !path },
        { action: ESetupAction.ModeExtractedUnswapped, label: "Keep Unswapped", disabled: !path },
        { action: ESetupAction.Back, label: "Back" },
      ];
    }
    return [
      { action: ESetupAction.ModeExtractedSwapped, label: "Extract & Swap", disabled: !path },
      { action: ESetupAction.ModeExtractedUnswapped, label: "Extract (Unswapped)", disabled: !path },
      { action: ESetupAction.ModeDisc, label: "Use Disc Directly", disabled: !path },
      { action: ESetupAction.Back, label: "Back" },
    ];
  }
  if (step === ESetupStep.Error) {
    return [
      { action: ESetupAction.Browse, label: "Browse Disc" },
      { action: ESetupAction.BrowseFolder, label: "Browse Folder" },
      { action: ESetupAction.Back, label: "Back" },
      quit,
    ];
  }
  if (step === ESetupStep.Done) return [{ action: ESetupAction.Continue, label: "Continue" }];

  return [];
}
