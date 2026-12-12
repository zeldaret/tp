import type { TBox } from "./layout";

export type TFreecamLayout = {
  panel: TBox;
  list: TBox;
  rowHeight: number;
  rowGap: number;
  rowFont: number;
  positionFont: number;
  hintFont: number;
  hintTop: number;
  actions: TBox | null;
  actionGap: number;
  actionFont: number;
  settingsButton: TBox | null;
  settingsFont: number;
};
