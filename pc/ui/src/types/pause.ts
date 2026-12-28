import type { TBox } from "./layout";

export enum EPauseItem {
  Resume = "resume",
  Escape = "escape",
  MapLoader = "maploader",
  Mods = "mods",
  TexturePacks = "texturepacks",
  Settings = "settings",
  More = "more",
  Title = "title",
  Exit = "exit",
  Freecam = "freecam",
  Screenshots = "screenshots",
  Updates = "updates",
  BugReport = "bugReport",
}

export enum EPauseZone {
  Main = "main",
  Bottom = "bottom",
  More = "more",
}

export type TPauseConfirm = {
  title: string;
  body: string;
  confirmLabel: string;
  danger: boolean;
};

export type TPauseEntry = {
  key: EPauseItem;
  label: string;
  hint?: string;
  danger?: boolean;
  confirm?: TPauseConfirm;
};

export type TPauseFocus = {
  zone: EPauseZone;
  index: number;
};

export type TPauseGridCell = {
  row: number;
  column: number;
  span: boolean;
};

export type TPlayTime = {
  sessionMinutes: number;
  playedMinutes: number;
};

export type TPauseLayout = {
  slabs: TBox[];
  bottom: TBox[];
  more: TBox;
  mapLoader: TBox;
  moreSlab: number;
  moreGap: number;
  slabFont: number;
  bottomFont: number;
  hintFont: number;
  bottomFrameScale: number;
};
