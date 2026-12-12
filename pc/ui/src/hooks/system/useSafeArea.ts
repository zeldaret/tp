import { useEffect, useState } from "react";
import type { TSafeArea } from "@/types/engine";
import { safeArea } from "@/engine/viewport";

const pollMS = 500;

function sameInsets(left: TSafeArea, right: TSafeArea): boolean {
  return left.top === right.top && left.right === right.right && left.bottom === right.bottom && left.left === right.left;
}

export function useSafeArea(): TSafeArea {
  const [insets, setInsets] = useState<TSafeArea>(safeArea);

  useEffect(() => {
    let shown = insets;

    const check = () => {
      const next = safeArea();
      if (sameInsets(next, shown)) return;

      shown = next;
      setInsets(next);
    };

    const poll = setInterval(check, pollMS);
    return () => clearInterval(poll);
  }, []);

  return insets;
}
