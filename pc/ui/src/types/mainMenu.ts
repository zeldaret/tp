import type { ESound } from "./bridge";
import type { EMenuKey } from "./input";
import type { TSaveSlot } from "./saves";
import type { TBox } from "./layout";

export enum EMenuItem {
  Continue = "continue",
  New = "new",
  Load = "load",
  Classic = "classic",
  Mods = "mods",
  Settings = "settings",
  More = "more",
  Quit = "quit",
  Screenshots = "screenshots",
  Updates = "updates",
  Music = "music",
  Backdrop = "backdrop",
}

export enum EMenuZone {
  Main = "main",
  Bottom = "bottom",
  More = "more",
  Corner = "corner",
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

export type TMenuPreferences = {
  musicMuted: boolean;
  screenshotsShown: boolean;
  toggleMusic: () => void;
  toggleScreenshots: () => void;
};

export type TMenuSecondaryLayout = {
  row: TBox;
  buttonWidth: number;
  buttonHeight: number;
  gap: number;
  font: number;
};

export type TMorePanelLayout = {
  panel: TBox;
  pad: number;
  slabTop: number;
  slabHeight: number;
  slabGap: number;
  crestSize: number;
};

export type TPhoneMenuLayout = {
  hero: TBox;
  slabs: TBox;
  slabHeight: number;
  slabGap: number;
};

export type TPhoneContinueLayout = {
  pad: number;
  innerWidth: number;
  titleFont: number;
  titleGap: number;
  ruleGap: number;
  nameFont: number;
  areaFont: number;
  areaGap: number;
  heartSize: number;
  heartSpacing: number;
  heartsPerRow: number;
  heartsGap: number;
  statsGap: number;
  columnGap: number;
  columnWidth: number;
  captionFont: number;
  captionGap: number;
  valueFont: number;
  skeletonBar: number;
};

export type TMenuTogglesLayout = {
  button: number;
  icon: number;
  gap: number;
};

export type TMenuActions = {
  pressed: EMenuItem | null;
  activate: (entry: TMenuEntry) => void;
  back: () => void;
};

export type TMenuContext = {
  intro: boolean;
  save: TSaveSlot | null;
  saveLoading: boolean;
  items: TMenuEntry[];
  entry: TMenuEntry | undefined;
  moreOpen: boolean;
  preferences: TMenuPreferences;
  pressed: EMenuItem | null;
  isFocused: (zone: EMenuZone, index: number) => boolean;
  hover: (next: TMenuFocus) => void;
  activate: (entry: TMenuEntry) => void;
  closeMore: (sound: ESound) => void;
};
