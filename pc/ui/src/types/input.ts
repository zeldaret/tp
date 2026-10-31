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
}

export enum EGlyphKind {
  Letter = "letter",
  Key = "key",
  Cross = "cross",
  Circle = "circle",
}

export type TPrompt = {
  label: string;
  kind: EGlyphKind;
  text: string;
};
