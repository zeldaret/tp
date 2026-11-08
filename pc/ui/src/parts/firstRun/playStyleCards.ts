import { EChoiceIcon, EPlayStyle } from "@/types/firstRun";
import type { TChoiceCard } from "@/types/firstRun";

export const playStyleCards: readonly TChoiceCard<EPlayStyle>[] = [
  { value: EPlayStyle.Courage, title: "Courage Reborn", description: "Quality of life improvements and modern conveniences.", icon: EChoiceIcon.Wolf },
  { value: EPlayStyle.Vanilla, title: "Vanilla", description: "The original experience, unmodified.", icon: EChoiceIcon.Triforce },
];
