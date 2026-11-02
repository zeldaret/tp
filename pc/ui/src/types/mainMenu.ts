import type { ESound } from "./bridge";
import type { EMenuKey } from "./input";
import type { TSaveSlot } from "./saves";

export enum EMenuItem {
  Continue = "continue",
  New = "new",
  Load = "load",
  Classic = "classic",
  Mods = "mods",
  TexturePacks = "texturepacks",
  Settings = "settings",
  More = "more",
  Quit = "quit",
  Screenshots = "screenshots",
  Updates = "updates",
}

export enum EMenuPage {
  Saves = "saves",
}

export enum EMenuZone {
  Main = "main",
  Bottom = "bottom",
  More = "more",
}

export type TMenuEntry = {
  key: EMenuItem;
  label: string;
  hint: string;
  danger?: boolean;
};

export type TMenuFocus = {
  zone: EMenuZone;
  index: number;
};

export type TMenuNavigation = {
  focus: TMenuFocus;
  entry: TMenuEntry | undefined;
  setFocus: (next: TMenuFocus) => void;
  focusOn: (next: TMenuFocus) => void;
  move: (key: EMenuKey) => void;
  isFocused: (zone: EMenuZone, index: number) => boolean;
};

export type TMoreMenu = {
  isOpen: boolean;
  open: () => void;
  close: (sound: ESound) => void;
};

export type TMenuActions = {
  pressed: EMenuItem | null;
  activate: (entry: TMenuEntry) => void;
  back: () => void;
};

export type TMenuContext = {
  save: TSaveSlot | null;
  saveLoading: boolean;
  items: TMenuEntry[];
  entry: TMenuEntry | undefined;
  moreOpen: boolean;
  pressed: EMenuItem | null;
  isFocused: (zone: EMenuZone, index: number) => boolean;
  hover: (next: TMenuFocus) => void;
  activate: (entry: TMenuEntry) => void;
  closeMore: (sound: ESound) => void;
};
