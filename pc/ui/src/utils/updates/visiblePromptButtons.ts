import { EUpdatePhase } from "@/types/updates";
import type { TUpdateButton, TUpdateState } from "@/types/updates";
import { continueButtons, promptInstallButtons, promptManualButtons, restartButtons } from "@/parts/updates/updateButtons";

const noButtons: readonly TUpdateButton[] = [];

export function visiblePromptButtons(state: TUpdateState | null): readonly TUpdateButton[] {
  switch (state?.phase) {
    case EUpdatePhase.Available:
      return state.canInstall ? promptInstallButtons : promptManualButtons;
    case EUpdatePhase.Downloading:
    case EUpdatePhase.Installing:
      return noButtons;
    case EUpdatePhase.Installed:
      return restartButtons;
  }

  return continueButtons;
}
