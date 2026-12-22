import { EGlyphKind, EInputMethod, EMenuKey } from "@/types/input";
import type { TGlyph } from "@/types/input";
import type { TSettingValues } from "@/types/settings";

type TPadFamily = Exclude<EInputMethod, EInputMethod.Keyboard>;

const boundActions: Readonly<Partial<Record<EMenuKey, number>>> = { [EMenuKey.Confirm]: 0, [EMenuKey.Back]: 1 };
const padSlot = 1;
const fallbackSlot = 0;
const unbound = "---";

const switchNames: Readonly<Record<string, string>> = {
  A: "b",
  B: "a",
  X: "y",
  Y: "x",
  L: "leftshoulder",
  R: "rightshoulder",
  Plus: "start",
  Minus: "back",
};

const letter = (text: string): TGlyph => ({ kind: EGlyphKind.Letter, text });
const key = (text: string): TGlyph => ({ kind: EGlyphKind.Key, text });
const shape = (kind: EGlyphKind): TGlyph => ({ kind, text: "" });

const padGlyphs: Readonly<Record<TPadFamily, Readonly<Record<string, TGlyph>>>> = {
  [EInputMethod.Xbox]: {
    a: letter("A"),
    b: letter("B"),
    x: letter("X"),
    y: letter("Y"),
    leftshoulder: key("LB"),
    rightshoulder: key("RB"),
    start: key("Menu"),
    back: key("View"),
  },
  [EInputMethod.Nintendo]: {
    a: letter("B"),
    b: letter("A"),
    x: letter("Y"),
    y: letter("X"),
    leftshoulder: key("L"),
    rightshoulder: key("R"),
    start: letter("+"),
    back: letter("-"),
  },
  [EInputMethod.PlayStation]: {
    a: shape(EGlyphKind.Cross),
    b: shape(EGlyphKind.Circle),
    x: shape(EGlyphKind.Square),
    y: shape(EGlyphKind.Triangle),
    leftshoulder: key("L1"),
    rightshoulder: key("R1"),
    start: key("Options"),
    back: key("Share"),
  },
};

const otherGlyphs: Readonly<Record<string, TGlyph>> = {
  leftstick: key("L3"),
  rightstick: key("R3"),
  guide: key("Home"),
  dpup: key("Up"),
  dpdown: key("Down"),
  dpleft: key("Left"),
  dpright: key("Right"),
};

export function boundGlyph(method: EInputMethod, menuKey: EMenuKey, values: TSettingValues): TGlyph | undefined {
  const action = boundActions[menuKey];
  if (method === EInputMethod.Keyboard || action === undefined) return undefined;

  let name = values[`rebind.${action}.${padSlot}`];
  if (name === unbound) name = values[`rebind.${action}.${fallbackSlot}`];
  if (typeof name !== "string") return undefined;

  const position = switchNames[name] ?? name;

  return padGlyphs[method][position] ?? otherGlyphs[position];
}
