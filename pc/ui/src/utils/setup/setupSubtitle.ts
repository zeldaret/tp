import { ESetupStep } from "@/types/setup";
import type { TSetupState } from "@/types/setup";
import { setupErrorHelp } from "./setupErrorHelp";

const subtitles: Readonly<Record<ESetupStep, string>> = {
  [ESetupStep.Idle]: "",
  [ESetupStep.Pick]: "Courage Reborn needs a copy of your own Twilight Princess disc or extracted game folder to begin.",
  [ESetupStep.ChooseMode]: "",
  [ESetupStep.Extracting]: "Copying the game files out of your disc image. This may take a minute.",
  [ESetupStep.Converting]: "Converting the game files for Courage Reborn. Almost there.",
  [ESetupStep.Done]: "Your game files are in place.",
  [ESetupStep.Error]: "",
  [ESetupStep.Finished]: "Your game files are in place.",
};

export function setupSubtitle(setup: TSetupState): string {
  if (setup.step === ESetupStep.Error) return setupErrorHelp(setup.error);
  if (setup.step === ESetupStep.ChooseMode) {
    if (setup.isFolder) {
      return "Swap Statically (recommended) runs best but uses more storage. Keep Unswapped uses less storage but lowers performance.";
    }
    return "Extract & Swap (recommended) runs best but uses the most storage. Extract (Unswapped) uses less storage but lowers performance. Use Disc Directly uses the least storage but has the lowest performance.";
  }
  return subtitles[setup.step];
}
