import type { TBox } from "./layout";

export enum EMapLoaderTab {
  Stages = 0,
  Cutscenes = 1,
}

export type TMapState = {
  stage: string;
  friendlyStage: string;
  startRoom: number;
  startSpawn: number;
  startLayer: number;
  liveRoom: number;
};

export type TMapStage = {
  id: string;
  name: string;
  category: string;
};

export type TMapLayer = {
  layerNo: number;
  name: string;
  isBuggy: boolean;
  spawns: number[];
};

export type TMapRoom = {
  roomNo: number;
  name: string;
  defaultSpawn: number;
  forcedLayer: number;
  isBuggy: boolean;
  layers: TMapLayer[];
};

export type TMapScan = {
  stageId: string;
  valid: boolean;
  rooms: TMapRoom[];
};

export type TMapCutscene = {
  event: string;
  label: string;
  stage: string;
  stageName: string;
  room: number;
  roomName: string;
};

export type TMapTarget = {
  room: number;
  spawn: number;
  layer: number;
};

export type TMapWarp = TMapTarget & {
  stage: string;
};

export type TMapPickedTarget = TMapTarget & {
  stageId: string;
};

export type TMapCustomField = {
  field: keyof TMapTarget;
  label: string;
};

export type TMapStageGroup = {
  category: string;
  stages: TMapStage[];
};

export type TMapStages = {
  query: string;
  groups: TMapStageGroup[];
  count: number;
  selected: TMapStage | null;
  setQuery: (query: string) => void;
  select: (stage: TMapStage) => void;
};

export type TMapRooms = {
  list: TMapRoom[];
  selected: TMapRoom | null;
  target: TMapTarget;
  select: (room: TMapRoom) => void;
  selectLayer: (layer: TMapLayer) => void;
  step: (field: keyof TMapTarget, delta: number) => void;
  warp: () => void;
};

export type TMapCutscenes = {
  query: string;
  list: TMapCutscene[];
  selected: TMapCutscene | null;
  setQuery: (query: string) => void;
  select: (cutscene: TMapCutscene) => void;
  play: () => void;
};

export type TMapLoader = {
  current: TMapState | null;
  stages: TMapStages;
  rooms: TMapRooms;
  cutscenes: TMapCutscenes;
};

export type TMapLoaderLayout = {
  tabs: TBox;
  body: TBox;
  notice: TBox;
  footer: TBox;
  tabFont: number;
  rowHeight: number;
  headerHeight: number;
  font: number;
  detailFont: number;
  buttonWidth: number;
  buttonHeight: number;
  searchHeight: number;
  searchFont: number;
  searchShare: number;
  stepperWidth: number;
  stepperHeight: number;
  stepperFont: number;
  stepperGap: number;
  stepperLabelHeight: number;
  stepperVertical: boolean;
  stacked: boolean;
};

export type TMapStagesLayout = {
  search: TBox;
  stages: TBox;
  roomsHeader: TBox;
  rooms: TBox;
  layersHeader: TBox;
  layers: TBox;
};

export type TMapCutscenesLayout = {
  search: TBox;
  list: TBox;
};

export enum EMapZone {
  Primary = 0,
  Rooms = 1,
  Layers = 2,
  Footer = 3,
}

export type TMapFocus = {
  zone: EMapZone;
  footer: number;
};

export type TMapNavigation = {
  focus: TMapFocus;
  point: (zone: EMapZone, footer?: number) => void;
};
