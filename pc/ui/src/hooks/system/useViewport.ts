import { useEffect, useState } from "react";
import type { TViewport } from "@/types/engine";
import { viewport } from "@/engine/viewport";

const pollMS = 500;

export function useViewport(): TViewport {
  const [size, setSize] = useState<TViewport>(viewport);

  useEffect(() => {
    let shown = size;

    const check = () => {
      const next = viewport();
      if (next.width === shown.width && next.height === shown.height) return;

      shown = next;
      setSize(next);
    };

    const poll = setInterval(check, pollMS);

    const prevInvalidate = (globalThis as { __cr_invalidateViewport?: () => void }).__cr_invalidateViewport;
    (globalThis as { __cr_invalidateViewport?: () => void }).__cr_invalidateViewport = () => {
      prevInvalidate?.();
      check();
    };

    return () => {
      clearInterval(poll);
      (globalThis as { __cr_invalidateViewport?: () => void }).__cr_invalidateViewport = prevInvalidate;
    };
  }, []);

  return size;
}
