import { EChoiceIcon, EModsChoice } from "@/types/firstRun";
import type { TChoiceCard } from "@/types/firstRun";

export const modsCards: readonly TChoiceCard<EModsChoice>[] = [
  { value: EModsChoice.Yes, title: "Yes", description: "Install the official mod pack.", icon: EChoiceIcon.Chest },
  { value: EModsChoice.No, title: "No", description: "Skip for now. You can install mods later from the menu.", icon: EChoiceIcon.Hourglass },
];
