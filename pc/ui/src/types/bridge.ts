import type { CrBridge } from "creact";

export enum EDispatchType {
  AudioPlay = "audio/play",
  AudioStop = "audio/stop",
  GameStart = "game/start",
}

export enum ETrack {
  Splash = "splash",
}

export enum EStartMode {
  New = "new",
  Continue = "continue",
  Load = "load",
}

export enum EBridgeEvent {
  InputConfirm = "input/confirm",
}

export type TCommand =
  | { type: EDispatchType.AudioPlay; track: ETrack }
  | { type: EDispatchType.AudioStop }
  | { type: EDispatchType.GameStart; mode: EStartMode; file?: string; slot?: number };

export type TEvent = { type: EBridgeEvent.InputConfirm };

export type TBridge = CrBridge<TCommand, TEvent>;
