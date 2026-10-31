import { useEffect, useRef } from "react";

export function useTimeout(onTimeout: () => void, delayMs: number, active = true): void {
  const handlerRef = useRef(onTimeout);
  handlerRef.current = onTimeout;

  useEffect(() => {
    if (!active) return;

    const timer = setTimeout(() => handlerRef.current(), delayMs);

    return () => clearTimeout(timer);
  }, [active, delayMs]);
}
