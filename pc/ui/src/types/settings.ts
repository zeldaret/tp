import type { CrElement, CrNodeRect } from "@getcreact/creact";
import type { EMenuKey } from "./input";
import type { TBox } from "./layout";

export type TSettingValue = boolean | number | string;

export type TSettingValues = Readonly<Record<string, TSettingValue>>;

export type TSettingValueStore = {
  values: TSettingValues;
  set: (id: string, value: TSettingValue) => void;
};

export type TSettings = {
  schema: readonly TSettingsCategory[] | null;
  values: TSettingValues;
  set: (id: string, value: TSettingValue) => void;
};

export enum ESettingKind {
  Header = "header",
  Toggle = "toggle",
  Slider = "slider",
  Select = "select",
  Rebind = "rebind",
  Controls = "controls",
}

export enum ESliderUnit {
  None = "",
  Percent = "%",
  Times = "x",
}

export type TSettingOption = {
  value: number;
  label: string;
};

export type THeaderItem = {
  kind: ESettingKind.Header;
  label: string;
};

export type TToggleItem = {
  kind: ESettingKind.Toggle;
  id: string;
  label: string;
  description: string;
  note?: string;
  preview?: boolean;
  confirm?: boolean;
};

export type TSliderItem = {
  kind: ESettingKind.Slider;
  id: string;
  label: string;
  description: string;
  step: number;
  unit: ESliderUnit;
  min: number;
  max: number;
  note?: string;
  preview?: boolean;
  confirm?: boolean;
};

export type TSelectItem = {
  kind: ESettingKind.Select;
  id: string;
  label: string;
  description: string;
  options: readonly TSettingOption[];
  note?: string;
  preview?: boolean;
  confirm?: boolean;
};

export type TRebindItem = {
  kind: ESettingKind.Rebind;
  id: string;
  label: string;
  description: string;
  action: number;
  slot: number;
  source: "keyboard" | "gamepad";
};

export type TControlsItem = {
  kind: ESettingKind.Controls;
  id: string;
  label: string;
  description: string;
  source: "keyboard" | "gamepad";
  items: readonly TRebindItem[];
  deadzones: readonly TSliderItem[];
  note?: string;
  preview?: boolean;
  confirm?: boolean;
};

export type TValueItem = TToggleItem | TSliderItem | TSelectItem | TControlsItem;

export type TRebind = {
  waitingId: string | null;
  start: (item: TRebindItem) => void;
};

export type TSettingItem = THeaderItem | TValueItem;

export type TSchemaCategory = {
  label: string;
  description: string;
  items: readonly (TSettingItem | TRebindItem)[];
};

export type TSettingsCategory = {
  label: string;
  description: string;
  items: readonly TSettingItem[];
};

export enum ESettingsZone {
  Tabs = "tabs",
  Rows = "rows",
}

export enum ESettingsNav {
  Tabs = "tabs",
  Rail = "rail",
}

export type TSettingsTabsNav = {
  kind: ESettingsNav.Tabs;
  box: TBox;
  font: number;
};

export type TSettingsRailNav = {
  kind: ESettingsNav.Rail;
  box: TBox;
  font: number;
  tabHeight: number;
  tabGap: number;
};

export type TSettingsNav = TSettingsTabsNav | TSettingsRailNav;

export type TSettingsLayout = {
  nav: TSettingsNav;
  list: TBox;
  listBody: TBox;
  rowFont: number;
  headerFont: number;
  rowHeight: number;
  headerHeight: number;
  rowGap: number;
};

export type TMenuSettingsLayout = {
  browser: TSettingsLayout;
  detail: TBox | null;
};

export type TSettingsFocus = {
  categories: readonly TSettingsCategory[];
  categoryIndex: number;
  category: TSettingsCategory | undefined;
  zone: ESettingsZone;
  rowIndex: number;
  followFocus: boolean;
  focusedItem: TValueItem | undefined;
  selectTab: (index: number) => void;
  hoverRow: (index: number) => void;
  peek: TSettingPeek;
  confirm: TSettingConfirm;
  change: (item: TValueItem, value: TSettingValue) => void;
  handleKey: (key: EMenuKey) => void;
  controls: TControlsItem | null;
  closeControls: () => void;
};

export type TSettingPeek = {
  item: TValueItem | undefined;
  rect: CrNodeRect | null;
  dragging: boolean;
  anchor: (handle: CrElement | null) => void;
  show: (item: TValueItem) => void;
  drag: (item: TValueItem, dragging: boolean) => void;
  hide: () => void;
};

export type TChosenSetting = {
  item: TValueItem;
  value: TSettingValue;
  previous: TSettingValue;
};

export type TPendingSetting = {
  item: TValueItem;
  previous: TSettingValue;
  onSettled?: () => void;
};

export type TSettingConfirm = {
  pending: TPendingSetting | null;
  shownValues: TSettingValues;
  choose: (item: TValueItem, value: TSettingValue) => void;
  leave: (onLeave: () => void) => void;
  keep: () => void;
  revert: () => void;
};

export type TRowGeometry = {
  labelWidth: number;
  padLeft: number;
  arrowSize: number;
  arrowHitWidth: number;
  arrowHitHeight: number;
  arrowGap: number;
  rightPad: number;
  controlWidth: number;
  controlHeight: number;
  controlHitHeight: number;
};
