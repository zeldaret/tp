import { EUpdatePhase } from "@/types/updates";
import type { TUpdateHeadline, TUpdateState } from "@/types/updates";

export function updateHeadline(state: TUpdateState | null): TUpdateHeadline {
  if (!state) return { title: "Checking for updates", detail: "" };

  const latest = state.latest?.version ?? "";
  switch (state.phase) {
    case EUpdatePhase.Checking:
      return { title: "Checking for updates", detail: "Looking for a newer version" };
    case EUpdatePhase.Available:
      return {
        title: `Version ${latest} is available`,
        detail: state.canInstall ? "Install it now and restart the game when it is done" : "Download it from the release page to update",
      };
    case EUpdatePhase.Downloading:
      return { title: `Downloading ${latest}`, detail: "This can take a minute" };
    case EUpdatePhase.Installing:
      return { title: `Installing ${latest}`, detail: "Replacing the game files" };
    case EUpdatePhase.Installed:
      return { title: "Update installed", detail: `Restart the game to start playing ${latest}` };
    case EUpdatePhase.Failed:
      return { title: "Update failed", detail: state.error };
  }

  if (state.updated) return { title: `Updated to ${state.updated.version}`, detail: "See what changed in the changelog" };
  if (state.phase === EUpdatePhase.UpToDate) return { title: "You are up to date", detail: `${state.current} is the newest release` };

  return { title: "Updates", detail: `You are on version ${state.current}` };
}
