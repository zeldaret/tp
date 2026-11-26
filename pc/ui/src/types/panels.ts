export type TPanelPadding = {
  pad: number;
  plateHeight: number;
  top: number;
};

export type TParchmentScale = {
  width: number;
  bodyFont: number;
  smallFont: number;
  labelWidth: number;
  glyph: number;
  gap: number;
};

export enum EParchmentTone {
  Plain = "plain",
  Note = "note",
  Good = "good",
  Mono = "mono",
}
