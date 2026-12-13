import type { TBox } from "./layout";

export enum EModsPacksTab {
  Mods = 0,
  TexturePacks = 1,
  Themes = 2,
}

export type TDetailsPopupLayout = {
  card: TBox;
  body: TBox;
  actions: TBox;
  buttonGap: number;
  buttonFont: number;
};

export type TModsPacksLayout = {
  tabs: TBox;
  actions: TBox;
  body: TBox;
  list: TBox;
  side: TBox;
  tabFont: number;
  popup: TDetailsPopupLayout;
};

export type TModsPacksTabProps = {
  tab: EModsPacksTab;
  active: boolean;
  onSelectTab: (tab: EModsPacksTab) => void;
  onSwitchTab: (delta: number) => void;
  onExit: () => void;
};
