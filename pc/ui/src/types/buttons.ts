export enum EArrowDirection {
  Left = "left",
  Right = "right",
  Up = "up",
  Down = "down",
}

export type TRowButton = {
  label: string;
  danger?: boolean;
  disabled?: boolean;
};
