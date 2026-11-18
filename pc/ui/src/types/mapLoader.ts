export interface IMapState {
  stage: string;
  friendlyStage: string;
  startRoom: number;
  startSpawn: number;
  startLayer: number;
  liveRoom: number;
}

export interface IMapStage {
  id: string;
  name: string;
  category: string;
}

export interface IRoomLayer {
  layerNo: number;
  name: string;
  isBuggy: boolean;
  spawns: number[];
}

export interface IMapRoom {
  roomNo: number;
  name: string;
  defaultSpawn: number;
  forcedLayer: number;
  isBuggy: boolean;
  layers: IRoomLayer[];
}

export interface IMapScan {
  stageId: string;
  valid: boolean;
  rooms: IMapRoom[];
}

export interface IMapWarpParams {
  stage: string;
  room: number;
  spawn: number;
  layer: number;
}
