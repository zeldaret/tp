import type { TViewport } from "@/types/engine";

const DESIGN_WIDTH = 1920;
const DESIGN_HEIGHT = 1080;

export function viewport(): TViewport {
  const live = (globalThis as { __cr_viewport?: Partial<TViewport> }).__cr_viewport;
  const width = live?.width;
  const height = live?.height;
  return {
    width: typeof width === "number" && width > 0 ? width : DESIGN_WIDTH,
    height: typeof height === "number" && height > 0 ? height : DESIGN_HEIGHT,
  };
}
