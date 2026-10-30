import { useEffect, useState } from "react";
import type { TViewport } from "@/types/engine";
import { viewport } from "@/engine/viewport";

const pollMS = 500;

export function useViewport(): TViewport {
  const [size, setSize] = useState<TViewport>(viewport);

  useEffect(() => {
    const poll = setInterval(() => {
      const next = viewport();
      setSize((current) => (current.width === next.width && current.height === next.height ? current : next));
    }, pollMS);

    return () => clearInterval(poll);
  }, []);

  return size;
}
