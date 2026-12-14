export type TBox = {
  left: number;
  top: number;
  width: number;
  height: number;
};

export type TPageFrameLayout = {
  headerHeight: number;
  footerHeight: number;
  footerPadBottom: number;
  gutterLeft: number;
  gutterRight: number;
  titlePlate: TBox;
  hintFont: number;
  versionFont: number;
  legendRight: number;
  showLegend: boolean;
  content: TBox;
};
