import { ESetupStep } from "@/types/setup";
import type { TSetupState } from "@/types/setup";
import { setupErrorHelp } from "./setupErrorHelp";

const subtitles: Readonly<Record<ESetupStep, string>> = {
  [ESetupStep.Idle]: "",
  [ESetupStep.Pick]: "Courage Reborn needs a copy of your own Twilight Princess disc to begin.",
  [ESetupStep.Extracting]: "Copying the game files out of your disc image. This may take a minute.",
  [ESetupStep.Converting]: "Converting the game files for Courage Reborn. Almost there.",
  [ESetupStep.Done]: "Your game files are in place.",
  [ESetupStep.Error]: "",
  [ESetupStep.Finished]: "Your game files are in place.",
};

export function setupSubtitle(setup: TSetupState): string {
  return setup.step === ESetupStep.Error ? setupErrorHelp(setup.error) : subtitles[setup.step];
}
