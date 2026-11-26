import { useState } from "react";
import { useTimeout } from "./useTimeout";

export function useReadyAfter(delayMs: number): boolean {
  const [ready, setReady] = useState(false);
  useTimeout(() => setReady(true), delayMs);

  return ready;
}
