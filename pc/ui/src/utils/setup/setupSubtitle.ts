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
      return "Choose how to use this folder: swap assets statically (takes more space) or keep unswapped assets (lower performance).";
    }
    return "Choose how to use this disc: extract and swap (recommended for lower end PCs, uses more storage), extract without swapping (less storage, perf drop), or read directly from disc (lowest storage, unmodified disc, higher perf drop).";
  }
  return subtitles[setup.step];
}
