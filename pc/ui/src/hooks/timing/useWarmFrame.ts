import { useEffect, useState } from "react";

const WARM_FRAME_MS = 64;
const WARM_FRAMES = 2;
const WARM_TIMEOUT_MS = 2500;

export function useWarmFrame(): boolean {
  const [warm, setWarm] = useState(false);

  useEffect(() => {
    let cancelled = false;
    let raf = 0;
    let last = 0;
    let streak = 0;

    const stop = (): void => {
      cancelled = true;
      cancelAnimationFrame(raf);
    };

    const loop = (now: number): void => {
      if (cancelled) return;
      if (last !== 0) {
        streak = now - last <= WARM_FRAME_MS ? streak + 1 : 0;
        if (streak >= WARM_FRAMES) {
          stop();
          setWarm(true);
          return;
        }
      }
      last = now;
      raf = requestAnimationFrame(loop);
    };

    raf = requestAnimationFrame(loop);
    const timeout = setTimeout(() => {
      stop();
      setWarm(true);
    }, WARM_TIMEOUT_MS);

    return () => {
      stop();
      clearTimeout(timeout);
    };
  }, []);

  return warm;
}
