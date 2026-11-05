import type { EGear } from "./saves";

export interface IIconProps {
  size: number;
}

export enum ERelicItem {
  PoeSoul = "poeSoul",
}

export type TGameItem = EGear | ERelicItem;
