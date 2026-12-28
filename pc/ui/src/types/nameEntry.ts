import type { TGameStart } from "./bridge";
import type { TBox } from "./layout";

export enum ENameField {
  Hero = 0,
  Horse = 1,
  File = 2,
}

export enum ENewGameStep {
  File = "file",
  Names = "names",
}

export type TNameRule = {
  label: string;
  fallback: string;
  maxLength: number;
  characters: RegExp;
};

export type TNameValues = Record<ENameField, string>;

export enum ENameKeyAction {
  Type = "type",
  Space = "space",
  Shift = "shift",
  Delete = "delete",
  Cancel = "cancel",
  Done = "done",
}

export type TNameKey = {
  action: ENameKeyAction;
  label: string;
  span: number;
};

export type TNameCursor = {
  row: number;
  column: number;
};

export type TNewGameNames = {
  playerName: string;
  horseName: string;
};

export type TNewGame = {
  step: ENewGameStep | null;
  fileName: string | null;
  begin: (start: TGameStart) => void;
  cancel: () => void;
  nameFile: (fileName: string) => void;
  confirm: (names: TNewGameNames) => void;
};

export type TNameKeyboardLayout = Pick<TNameEntryLayout, "keyboard" | "keyHeight" | "keyGap" | "keyUnit" | "keyRadius" | "keyFont">;

export type TNameEntryLayout = {
  panel: TBox;
  fields: Record<ENameField, TBox>;
  keyboard: TBox;
  legend: TBox;
  hint: TBox | null;
  actions: TBox | null;
  showLegend: boolean;
  showKeyboard: boolean;
  focusOnSelect: boolean;
  keyHeight: number;
  keyGap: number;
  keyUnit: number;
  keyRadius: number;
  fieldLabelFont: number;
  fieldFont: number;
  keyFont: number;
  legendFont: number;
  hintFont: number;
  actionWidth: number;
  actionHeight: number;
  actionFont: number;
  glyph: number;
};
