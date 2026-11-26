import type { Dispatch, SetStateAction } from "react";
import type { TBox } from "./layout";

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

export type TMapTarget = {
  room: number;
  spawn: number;
  layer: number;
};

export type TMapWarp = TMapTarget & {
  stage: string;
};

export type TMapPickedRoom = {
  stageId: string;
  roomNo: number;
};

export type TMapCategory = {
  name: string;
  active: boolean;
};

export type TMapCustomField = {
  field: keyof TMapTarget;
  label: string;
};

export type TMapStages = {
  categories: TMapCategory[];
  query: string;
  list: TMapStage[];
  selected: TMapStage | null;
  selectCategory: (category: TMapCategory) => void;
  setQuery: Dispatch<SetStateAction<string>>;
  select: (stage: TMapStage) => void;
};

export type TMapRooms = {
  list: TMapRoom[];
  selected: TMapRoom | null;
  select: (room: TMapRoom) => void;
  pickLayer: (room: TMapRoom, layer: TMapLayer) => void;
  warp: (room: TMapRoom) => void;
};

export type TMapCustomWarp = {
  target: TMapTarget;
  step: (field: keyof TMapTarget, delta: number) => void;
  warp: () => void;
};

export type TMapLoader = {
  live: TMapState | null;
  stages: TMapStages;
  rooms: TMapRooms;
  custom: TMapCustomWarp;
};

export type TMapColumnLayout = {
  header: TBox;
  list: TBox;
};

export type TMapLoaderLayout = {
  header: TBox;
  tabs: TBox;
  search: TBox;
  stages: TMapColumnLayout;
  rooms: TMapColumnLayout;
  footer: TBox;
};
