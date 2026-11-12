import type { EMenuKey } from "./input";
import type { TBox } from "./layout";

export enum EModKind {
  Code = "code",
  Asset = "asset",
  Mixed = "mixed",
}

export type TMod = {
  id: string;
  name: string;
  author: string;
  version: string;
  kind: EModKind;
  enabled: boolean;
  description: string;
  rootPath: string;
  error: string;
  needsRestart: boolean;
};

export type TPickedMod = {
  id: string;
  original: TMod[];
};

export enum EModsZone {
  Head = "head",
  List = "list",
  Actions = "actions",
}

export type TModsLayout = {
  content: TBox;
  summary: TBox;
  folder: TBox;
  list: TBox;
  listBody: TBox;
  side: TBox;
  detail: TBox;
  actions: TBox;
  rowHeight: number;
  rowGap: number;
  rowFont: number;
  buttonHeight: number;
  buttonFont: number;
  bodyFont: number;
  smallFont: number;
};

export type TModCommands = {
  openFolder: () => void;
  toggle: (mod: TMod) => void;
  move: (mod: TMod, index: number) => void;
  placed: (mod: TMod, index: number) => void;
};

export type TModsFocus = {
  mods: TMod[];
  zone: EModsZone;
  index: number;
  mod: TMod | undefined;
  picked: TPickedMod | null;
  canMove: boolean;
  focusZone: (zone: EModsZone) => void;
  focusRow: (index: number) => void;
  toggle: (index: number) => void;
  nudge: (from: number, delta: number) => void;
  pressAction: () => void;
  handleKey: (key: EMenuKey) => void;
};
