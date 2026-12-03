import type { EGear } from "./saves";

export interface IIconProps {
  size: number;
  className?: string;
}

export interface IToggleIconProps extends IIconProps {
  color: string;
  off: boolean;
}

export enum ERelicItem {
  PoeSoul = "poeSoul",
}

export type TGameItem = EGear | ERelicItem;
