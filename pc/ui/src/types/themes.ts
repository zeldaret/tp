import type { TBox } from "./layout";

export type TTheme = {
  id: string;
  name: string;
  author: string;
  version: string;
  bridge: string;
  description: string;
  preview: string;
  previewUrl: string;
  previewWidth?: number;
  previewHeight?: number;
  active: boolean;
  selected: boolean;
  builtIn: boolean;
  packed: boolean;
};

export enum EThemesHeadAction {
  Reload = 0,
  OpenFolder = 1,
}

export enum EThemesZone {
  Head = "head",
  List = "list",
}

export type TThemes = {
  themes: TTheme[] | null;
  select: (id: string) => void;
  reload: () => void;
  openFolder: () => void;
};

export type TThemesLayout = {
  head: TBox;
  headActions: TBox;
  summary: TBox;
  showSummary: boolean;
  list: TBox;
  listBody: TBox;
  preview: TBox;
  detail: TBox;
  popupPreview: TBox;
  popupDetail: TBox;
  rowHeight: number;
  rowFont: number;
  rowGap: number;
  detailsWidth: number;
  buttonHeight: number;
  headButtonWidth: number;
  buttonGap: number;
  buttonFont: number;
};
