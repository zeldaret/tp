import { EGlyphKind, EInputMethod } from "@/types/input";
import type { TPrompt } from "@/types/input";

// Placeholder for actually showing the keys based on controller

export const CONFIRM_BACK_PROMPTS: Readonly<Record<EInputMethod, readonly TPrompt[]>> = {
  [EInputMethod.Keyboard]: [
    { label: "Confirm", kind: EGlyphKind.Key, text: "Enter" },
    { label: "Back", kind: EGlyphKind.Key, text: "Esc" },
  ],
  [EInputMethod.Xbox]: [
    { label: "Confirm", kind: EGlyphKind.Letter, text: "A" },
    { label: "Back", kind: EGlyphKind.Letter, text: "B" },
  ],
  [EInputMethod.Nintendo]: [
    { label: "Confirm", kind: EGlyphKind.Letter, text: "A" },
    { label: "Back", kind: EGlyphKind.Letter, text: "B" },
  ],
  [EInputMethod.PlayStation]: [
    { label: "Confirm", kind: EGlyphKind.Cross, text: "" },
    { label: "Back", kind: EGlyphKind.Circle, text: "" },
  ],
};
