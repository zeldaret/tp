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

export type TScreenshotsGridMetrics = {
  columns: number;
  rows: number;
  gap: number;
  captionHeight: number;
  frameInset: number;
};

export type TScreenshotsGrid = {
  grid: TBox;
  cells: TBox[];
};

export type TScreenshotsPager = {
  previous: TBox;
  next: TBox;
  arrowSize: number;
};

export type TScreenshotsPanel = {
  box: TBox;
  buttonHeight: number;
  gap: number;
  titleFont: number;
  bodyFont: number;
  arrowSize: number;
};

export type TScreenshotsLayout = {
  content: TBox;
  cells: TBox[];
  columns: number;
  captionHeight: number;
  footer: TBox;
  viewer: TBox;
  viewerCaption: TBox;
  pager: TScreenshotsPager | null;
  panel: TScreenshotsPanel | null;
  frameInset: number;
  buttonHeight: number;
  buttonWidth: number;
  captionFont: number;
  buttonFont: number;
  markerSize: number;
};
