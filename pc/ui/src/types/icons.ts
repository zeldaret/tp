import type { EGear } from "./saves";

export interface IIconProps {
  size: number;
  className?: string;
}

export enum ERelicItem {
  PoeSoul = "poeSoul",
}

export type TGameItem = EGear | ERelicItem;
