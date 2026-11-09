import { useEffect, useState } from "react";
import type { TViewport } from "@/types/engine";
import { viewport } from "@/engine/viewport";

const pollMS = 500;

export function useViewport(): TViewport {
  const [size, setSize] = useState<TViewport>(viewport);

  useEffect(() => {
    let shown = size;

    const poll = setInterval(() => {
      const next = viewport();
      if (next.width === shown.width && next.height === shown.height) return;

      shown = next;
      setSize(next);
    }, pollMS);

    return () => clearInterval(poll);
  }, []);

  return size;
}
