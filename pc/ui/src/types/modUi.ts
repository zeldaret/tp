import type { ComponentType } from "react";
import type { TBox } from "./layout";

export enum EModUiKind {
  Panel = "panel",
  Popup = "popup",
}

export type TModState = Record<string, unknown>;

export type TModEmit = (action: string, data?: unknown) => void;

export type TModUiProps = {
  modId: string;
  state: TModState;
  emit: TModEmit;
};

export type TModUiEntry = {
  Panel: ComponentType<TModUiProps>;
  title?: string;
};

export type TModPanel = {
  modId: string;
  title: string;
  Panel: ComponentType<TModUiProps>;
};

export type TModUiLayout = {
  width: number;
  height: number;
  scale: number;
};

export type TModPanelLayout = {
  card: TBox;
  pad: number;
  headerHeight: number;
  headerGap: number;
  contentWidth: number;
  contentHeight: number;
  viewWidth: number;
  barWidth: number;
  barGap: number;
  titleFont: number;
  closeWidth: number;
  closeHeight: number;
  closeFont: number;
  content: TModUiLayout;
};

export type TModUiKit = {
  colors: Record<string, string>;
  fonts: Record<string, string>;
  classNames: Record<string, string>;
  styles: Record<string, Record<string, unknown>>;
  layout: TModUiLayout;
  components: Record<string, ComponentType<any>>;
};

export type TModRegister = (modId: string, entry: TModUiEntry) => void;

export type TModGlobals = typeof globalThis & {
  React?: unknown;
  __CREACT_REACT__?: unknown;
  __CR_MOD_UI__?: TModUiKit;
  __cr_mod_register?: TModRegister;
  __cr_mod_register_panel?: TModRegister;
  __cr_mod_register_popup?: TModRegister;
};

export type TLoadedModUi = {
  entry: TModUiEntry;
  state: TModState;
};

export type TModPanelState = {
  panel: TModPanel | null;
  state: TModState;
  emit: TModEmit;
  close: () => void;
};
