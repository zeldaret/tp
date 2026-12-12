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
  hasPanel: boolean;
};

export enum EModsZone {
  Head = "head",
  List = "list",
}

export enum EModsHeadAction {
  Browse = 0,
  Reload = 1,
  OpenFolder = 2,
}

export enum EModPopupAction {
  Toggle = 0,
  LoadOrder = 1,
  OpenMenu = 2,
}

export type TModsLayout = {
  content: TBox;
  summary: TBox;
  showSummary: boolean;
  headActions: TBox;
  folder: TBox;
  list: TBox;
  listBody: TBox;
  side: TBox;
  detail: TBox;
  rowHeight: number;
  rowGap: number;
  rowFont: number;
  orderWidth: number;
  toggleWidth: number;
  toggleHeight: number;
  menuWidth: number;
  detailsWidth: number;
  clipRowText: boolean;
  buttonHeight: number;
  headButtonWidth: number;
  moveButtonWidth: number;
  buttonGap: number;
  buttonFont: number;
  smallFont: number;
};

export type TModCommands = {
  browse: () => void;
  openFolder: () => void;
  reload: () => void;
  toggle: (mod: TMod) => void;
  move: (mod: TMod, index: number) => void;
  placed: (mod: TMod, index: number) => void;
  openMenu: (mod: TMod) => void;
};

export type TModsFocus = {
  mods: TMod[];
  zone: EModsZone;
  index: number;
  button: number;
  mod: TMod | undefined;
  picked: TMod | null;
  moving: boolean;
  canMove: boolean;
  focusZone: (zone: EModsZone, action?: number) => void;
  focusRow: (index: number) => void;
  toggle: (index: number) => void;
  runHeadAction: (action: number) => void;
  shift: (delta: number) => void;
  toggleMove: () => void;
  cancelMove: () => void;
  openMenu: (index: number) => void;
  dragStart: (index: number) => void;
  dragTo: (index: number) => void;
  dragEnd: () => void;
  handleKey: (key: EMenuKey) => void;
};
