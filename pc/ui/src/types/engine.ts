import type { CrNodeHandle } from "@getcreact/creact";

export type TDirectEngine = {
  setProps: (handle: CrNodeHandle, propsJson: string) => void;
};

export type TViewport = {
  width: number;
  height: number;
};

export type TDisplayMetrics = {
  contentScale: number;
};

export enum EFormFactor {
  Desktop = "desktop",
  Phone = "phone",
}

export type TSafeArea = {
  top: number;
  right: number;
  bottom: number;
  left: number;
};

export type TUiScale = {
  screen: TViewport;
  scale: number;
  px: (basePixels: number) => number;
  formFactor: EFormFactor;
  frame: TViewport;
  safeArea: TSafeArea;
};
