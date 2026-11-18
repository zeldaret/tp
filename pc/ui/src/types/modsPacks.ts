import type { TBox } from "./layout";

export enum EModsPacksTab {
  Mods = 0,
  TexturePacks = 1,
  Themes = 2,
}

export type TModsPacksLayout = {
  tabs: TBox;
  body: TBox;
  tabFont: number;
};

export type TModsPacksTabProps = {
  tab: EModsPacksTab;
  active: boolean;
  onSelectTab: (tab: EModsPacksTab) => void;
  onSwitchTab: (delta: number) => void;
  onExit: () => void;
};
