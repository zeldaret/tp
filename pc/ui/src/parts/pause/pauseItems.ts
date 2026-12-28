import { EPauseItem } from "@/types/pause";
import type { TPauseEntry } from "@/types/pause";

export const pauseMainItems: readonly TPauseEntry[] = [
  { key: EPauseItem.Resume, label: "Resume" },
  {
    key: EPauseItem.Escape,
    label: "Escape",
    confirm: {
      title: "Escape to Checkpoint",
      body: "Escaping may lead to glitches and softlocks. Only use it when you are stuck and it is safe to do so.",
      confirmLabel: "Escape",
      danger: true,
    },
  },
  { key: EPauseItem.Mods, label: "Mods & Packs" },
  { key: EPauseItem.Settings, label: "System Settings" },
  { key: EPauseItem.More, label: "More" },
];

export const pauseBottomItems: readonly TPauseEntry[] = [
  {
    key: EPauseItem.Title,
    label: "Return to Title",
    confirm: {
      title: "Return to Title",
      body: "Any progress since your last save will be lost. Return to the title screen?",
      confirmLabel: "Return",
      danger: false,
    },
  },
  {
    key: EPauseItem.Exit,
    label: "Exit",
    danger: true,
    confirm: {
      title: "Exit Courage Reborn",
      body: "Any progress since your last save will be lost. Quit the game?",
      confirmLabel: "Exit",
      danger: true,
    },
  },
];

export const pauseMoreItems: readonly TPauseEntry[] = [
  { key: EPauseItem.MapLoader, label: "Map Loader", hint: "Load any stage or cutscene" },
  { key: EPauseItem.Freecam, label: "Freecam", hint: "Fly the camera around freely" },
  { key: EPauseItem.Screenshots, label: "Screenshots", hint: "View and manage your screenshots" },
  { key: EPauseItem.Updates, label: "Check for Updates", hint: "See what's new and update the game" },
  { key: EPauseItem.BugReport, label: "Report a Bug", hint: "Tell us what went wrong" },
];

export const pauseMoreIndex = pauseMainItems.findIndex((entry) => entry.key === EPauseItem.More);

export const pauseMapLoaderIndex = pauseMoreItems.findIndex((entry) => entry.key === EPauseItem.MapLoader);

export const pauseModsIndex = pauseMainItems.findIndex((entry) => entry.key === EPauseItem.Mods);

export const pauseSettingsIndex = pauseMainItems.findIndex((entry) => entry.key === EPauseItem.Settings);

export const pauseScreenshotsIndex = pauseMoreItems.findIndex((entry) => entry.key === EPauseItem.Screenshots);

export const pauseBugReportIndex = pauseMoreItems.findIndex((entry) => entry.key === EPauseItem.BugReport);
