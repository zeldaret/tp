export enum EArrowDirection {
  Left = "left",
  Right = "right",
  Up = "up",
  Down = "down",
}

export interface IArrowIconProps {
  size: number;
}

export type TRowButton = {
  label: string;
  danger?: boolean;
  disabled?: boolean;
};
