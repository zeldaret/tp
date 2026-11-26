import type { EMenuKey } from "./input";

export type TZone<TZoneId extends string> = {
  id: TZoneId;
  count: number;
  vertical?: boolean;
  up?: TZoneId;
  down?: TZoneId;
  left?: TZoneId;
  right?: TZoneId;
};

export type TZoneFocus<TZoneId extends string> = {
  zone: TZoneId;
  index: number;
  indexOf: (zone: TZoneId) => number;
  focus: (zone: TZoneId, index?: number) => void;
  move: (key: EMenuKey) => void;
};
