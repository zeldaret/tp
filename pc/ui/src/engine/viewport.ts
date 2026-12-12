import type { TSafeArea, TViewport } from "@/types/engine";

const DESIGN_WIDTH = 1920;
const DESIGN_HEIGHT = 1080;

type TLiveViewport = Partial<TViewport> & { safeArea?: Partial<TSafeArea> };

function liveViewport(): TLiveViewport | undefined {
  return (globalThis as { __cr_viewport?: TLiveViewport }).__cr_viewport;
}

function inset(value: number | undefined): number {
  return typeof value === "number" && value > 0 ? value : 0;
}

export function safeArea(): TSafeArea {
  const live = liveViewport()?.safeArea;
  return {
    top: inset(live?.top),
    right: inset(live?.right),
    bottom: inset(live?.bottom),
    left: inset(live?.left),
  };
}

export function viewport(): TViewport {
  const live = liveViewport();
  const width = live?.width;
  const height = live?.height;
  return {
    width: typeof width === "number" && width > 0 ? width : DESIGN_WIDTH,
    height: typeof height === "number" && height > 0 ? height : DESIGN_HEIGHT,
  };
}
