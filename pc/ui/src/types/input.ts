export enum EInputMethod {
  Keyboard = "keyboard",
  Xbox = "xbox",
  PlayStation = "playstation",
  Nintendo = "nintendo",
}

export enum EMenuKey {
  Up = "up",
  Down = "down",
  Left = "left",
  Right = "right",
  Confirm = "confirm",
  Back = "back",
  Prev = "prev",
  Next = "next",
  Extra = "extra",
}

export enum EKeyLayer {
  Page = 0,
  Dialog = 10,
}

export enum EGlyphKind {
  Letter = "letter",
  Key = "key",
  Cross = "cross",
  Circle = "circle",
  Triangle = "triangle",
  Square = "square",
}

export type TPromptKey = EMenuKey.Confirm | EMenuKey.Back | EMenuKey.Prev | EMenuKey.Next | EMenuKey.Extra;

export type TGlyph = {
  kind: EGlyphKind;
  text: string;
};

export type TSourceKeyEvent = KeyboardEvent & {
  legacyKey?: string;
};

export type TKeyListener = {
  id: number;
  layer: EKeyLayer;
  press: (key: EMenuKey) => void;
};

export type TLegendEntry = {
  key: TPromptKey;
  label: string;
};
