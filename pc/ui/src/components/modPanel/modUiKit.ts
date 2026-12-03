import "./modUiKit.css";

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
};

export const modUiFonts = {
  body: "Raleway-Variable",
  display: "CinzelDecorative-Black",
  mono: "GeistMono-Regular",
};

export const modUiClassNames = {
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
};

const buttonBase = {
  height: 42,
  paddingLeft: 12,
  paddingRight: 12,
  alignItems: "center",
  justifyContent: "center",
  alignSelf: "flex-start",
  borderWidth: 1,
  borderStyle: "solid",
  borderRadius: 3,
};

export const modUiStyles = {
  panel: {
    flexDirection: "column",
    overflow: "hidden",
    backgroundColor: modUiColors.bg,
    borderWidth: 1,
    borderStyle: "solid",
    borderColor: modUiColors.border,
    borderRadius: 8,
    fontFamily: modUiFonts.body,
  },
  scroll: {
    flexDirection: "column",
    flexGrow: 1,
    overflow: "scroll",
  },
  btn: {
    ...buttonBase,
    backgroundColor: modUiColors.card,
    borderColor: modUiColors.border,
  },
  btnActive: {
    ...buttonBase,
    backgroundColor: modUiColors.accent,
    borderColor: modUiColors.gold,
  },
};
