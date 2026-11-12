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
  active: boolean;
  selected: boolean;
  builtIn: boolean;
  packed: boolean;
};

export type TThemes = {
  themes: TTheme[] | null;
  select: (id: string) => void;
};

export type TThemesLayout = {
  list: TBox;
  listBody: TBox;
  preview: TBox;
  detail: TBox;
  rowHeight: number;
  rowFont: number;
  rowGap: number;
};
