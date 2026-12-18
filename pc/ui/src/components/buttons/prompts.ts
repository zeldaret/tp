import { EGlyphKind, EInputMethod, EMenuKey } from "@/types/input";
import type { TGlyph, TLegendEntry, TPromptKey } from "@/types/input";

// Placeholder for actually showing the keys based on controller

const promptGlyphs: Readonly<Record<EInputMethod, Readonly<Record<TPromptKey, TGlyph>>>> = {
  [EInputMethod.Keyboard]: {
    [EMenuKey.Confirm]: { kind: EGlyphKind.Key, text: "Enter" },
    [EMenuKey.Back]: { kind: EGlyphKind.Key, text: "Esc" },
    [EMenuKey.Prev]: { kind: EGlyphKind.Key, text: "Q" },
    [EMenuKey.Next]: { kind: EGlyphKind.Key, text: "E" },
    [EMenuKey.Extra]: { kind: EGlyphKind.Key, text: "R" },
  },
  [EInputMethod.Xbox]: {
    [EMenuKey.Confirm]: { kind: EGlyphKind.Letter, text: "A" },
    [EMenuKey.Back]: { kind: EGlyphKind.Letter, text: "B" },
    [EMenuKey.Prev]: { kind: EGlyphKind.Key, text: "LB" },
    [EMenuKey.Next]: { kind: EGlyphKind.Key, text: "RB" },
    [EMenuKey.Extra]: { kind: EGlyphKind.Letter, text: "Y" },
  },
  [EInputMethod.Nintendo]: {
    [EMenuKey.Confirm]: { kind: EGlyphKind.Letter, text: "A" },
    [EMenuKey.Back]: { kind: EGlyphKind.Letter, text: "B" },
    [EMenuKey.Prev]: { kind: EGlyphKind.Key, text: "L" },
    [EMenuKey.Next]: { kind: EGlyphKind.Key, text: "R" },
    [EMenuKey.Extra]: { kind: EGlyphKind.Letter, text: "X" },
  },
  [EInputMethod.PlayStation]: {
    [EMenuKey.Confirm]: { kind: EGlyphKind.Cross, text: "" },
    [EMenuKey.Back]: { kind: EGlyphKind.Circle, text: "" },
    [EMenuKey.Prev]: { kind: EGlyphKind.Key, text: "L1" },
    [EMenuKey.Next]: { kind: EGlyphKind.Key, text: "R1" },
    [EMenuKey.Extra]: { kind: EGlyphKind.Triangle, text: "" },
  },
};

export const confirmBackLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Confirm" },
  { key: EMenuKey.Back, label: "Back" },
];

export function promptGlyph(method: EInputMethod, key: TPromptKey): TGlyph {
  return promptGlyphs[method][key];
}
