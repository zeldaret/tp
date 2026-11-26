import type { ComponentType } from "react";

const btnBase = {
  height: 42,
  paddingLeft: 12,
  paddingRight: 12,
  alignItems: "center" as const,
  justifyContent: "center" as const,
  alignSelf: "flex-start" as const,
  borderWidth: 1,
  borderStyle: "solid" as const,
  borderRadius: 3,
};

export const modUiColors = {
  bg: "#060906",
  card: "#0b140e",
  panel: "#0d1a12",
  accent: "#3fa978",
  danger: "#c0554f",
  text: "#eee8d4",
  dim: "#adb3b8",
  gold: "#c9a84c",
  border: "#826c36",
  buttonText: "#e7ddba",
  buttonTextHover: "#fbf3dc",
  buttonTextOn: "#060906",
} as const;

export const modUiFonts = {
  body: "Raleway-Variable",
  display: "CinzelDecorative-Black",
  mono: "GeistMono-Regular",
} as const;

export const modUiClass = {
  panel: "crPanel",
  scroll: "crScroll",
  header: "crHeader",
  row: "crRow",
  col: "crCol",
  title: "crTitle",
  heading: "crHeading",
  body: "crBody",
  muted: "crMuted",
  accent: "crAccent",
  btn: "crBtn",
  btnLabel: "crBtnLabel",
  btnActive: "crBtnActive",
  btnActiveLabel: "crBtnActiveLabel",
  btnSecondary: "crBtnSecondary",
  btnSecondaryLabel: "crBtnSecondaryLabel",
  divider: "crDivider",
} as const;

export const modUiStyles = {
  panel: {
    flexDirection: "column" as const,
    overflow: "hidden" as const,
    backgroundColor: modUiColors.bg,
    borderWidth: 1,
    borderStyle: "solid" as const,
    borderColor: modUiColors.border,
    borderRadius: 8,
    fontFamily: modUiFonts.body,
  },
  scroll: {
    flexDirection: "column" as const,
    flexGrow: 1,
    overflow: "scroll" as const,
  },
  btn: {
    ...btnBase,
    backgroundColor: modUiColors.card,
    borderColor: modUiColors.border,
  },
  btnActive: {
    ...btnBase,
    backgroundColor: modUiColors.accent,
    borderColor: modUiColors.gold,
  },
};

export type TModUiLayout = {
  width: number;
  height: number;
  scale: number;
};

export type TModUiComponents = {
  FrameButton: ComponentType<any>;
  GoldSlab: ComponentType<any>;
};

export type TModUiKit = {
  colors: typeof modUiColors;
  fonts: typeof modUiFonts;
  classNames: typeof modUiClass;
  styles: typeof modUiStyles;
  layout: TModUiLayout;
  components?: TModUiComponents;
};

const defaultLayout: TModUiLayout = {
  width: 780,
  height: 560,
  scale: 1,
};

export function ensureModUiKit(): TModUiKit {
  const global = globalThis as any;
  if (global.__CR_MOD_UI__) return global.__CR_MOD_UI__ as TModUiKit;

  const kit: TModUiKit = {
    colors: modUiColors,
    fonts: modUiFonts,
    classNames: modUiClass,
    styles: modUiStyles,
    layout: { ...defaultLayout },
  };
  global.__CR_MOD_UI__ = kit;
  return kit;
}

export function setModUiLayout(next: TModUiLayout): void {
  const kit = ensureModUiKit();
  const cur = kit.layout;
  if (cur.width === next.width && cur.height === next.height && cur.scale === next.scale) return;
  kit.layout = next;
}
