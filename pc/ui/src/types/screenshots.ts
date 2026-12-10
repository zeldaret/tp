import type { TBox } from "./layout";

export type TScreenshot = {
  file: string;
  timestamp: number;
  size: number;
  inMenu: boolean;
};

export enum EScreenshotsZone {
  Grid = "grid",
  Tools = "tools",
}

export type TScreenshotsLayout = {
  content: TBox;
  cells: TBox[];
  columns: number;
  captionHeight: number;
  footer: TBox;
  viewer: TBox;
  viewerCaption: TBox;
  frameInset: number;
  buttonHeight: number;
  buttonWidth: number;
  captionFont: number;
  buttonFont: number;
  markerSize: number;
};
