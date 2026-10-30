import type { CrNodeHandle } from "creact";

export type TDirectEngine = {
  setProps: (handle: CrNodeHandle, propsJson: string) => void;
};

export type TViewport = {
  width: number;
  height: number;
};
