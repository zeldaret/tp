import type { EMenuKey } from "./input";
import type { TBox } from "./layout";

export type TTexturePack = {
  id: string;
  name: string;
  path: string;
  preview: boolean;
  enabled: boolean;
};

export type TTexturePackState = {
  enabled: boolean;
  textureCount: number;
};

export type TTexturePacks = TTexturePackState & {
  packs: TTexturePack[];
};

export enum ETexturePacksZone {
  Head = "head",
  List = "list",
}

export enum EPacksHeadAction {
  Reload = 0,
  OpenFolder = 1,
}

export enum EEmptyPacksAction {
  OpenFolder = 0,
  Reload = 1,
}

export enum EPackPopupAction {
  Toggle = 0,
  LoadOrder = 1,
}

export type TTexturePacksLayout = {
  head: TBox;
  showSummary: boolean;
  headActions: TBox;
  list: TBox;
  listBody: TBox;
  side: TBox;
  preview: TBox;
  detailBelowPreview: TBox;
  popupPreview: TBox;
  popupDetail: TBox;
  rowHeight: number;
  rowGap: number;
  rowFont: number;
  toggleWidth: number;
  toggleHeight: number;
  detailsWidth: number;
  clipRowText: boolean;
  buttonHeight: number;
  headButtonWidth: number;
  buttonGap: number;
  buttonFont: number;
};

export type TTexturePackCommands = {
  openFolder: () => void;
  reload: () => void;
  togglePack: (pack: TTexturePack) => void;
  movePack: (pack: TTexturePack, index: number) => void;
  placed: (pack: TTexturePack, index: number) => void;
};

export type TTexturePacksFocus = {
  packs: TTexturePack[];
  zone: ETexturePacksZone;
  index: number;
  button: number;
  pack: TTexturePack | undefined;
  picked: TTexturePack | null;
  moving: boolean;
  canMove: boolean;
  focusZone: (zone: ETexturePacksZone, action?: number) => void;
  focusRow: (index: number) => void;
  togglePack: (index: number) => void;
  runHeadAction: (action: number) => void;
  runEmptyAction: (action: number) => void;
  shift: (delta: number) => void;
  toggleMove: () => void;
  cancelMove: () => void;
  dragStart: (index: number) => void;
  dragTo: (index: number) => void;
  dragEnd: () => void;
  handleKey: (key: EMenuKey) => void;
};
