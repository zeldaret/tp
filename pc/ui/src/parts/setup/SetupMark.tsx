import { useEffect, useRef, useState } from "react";
import type { TSetupLayout } from "@/types/setup";
import { Wordmark } from "@/components/branding/Wordmark";
import { markFrame } from "./markFlight";
import "./setupMark.css";

const flightMS = 1400;
const maxStepMS = 50;

export interface ISetupMarkProps {
  layout: TSetupLayout;
  flying: boolean;
  onLanded: () => void;
}

export function SetupMark({ layout, flying, onLanded }: ISetupMarkProps) {
  const [progress, setProgress] = useState(0);
  const onLandedRef = useRef(onLanded);
  onLandedRef.current = onLanded;

  useEffect(() => {
    if (!flying) return;

    let raf = 0;
    let last = 0;
    let elapsed = 0;

    const loop = (now: number): void => {
      elapsed += last === 0 ? 0 : Math.min(maxStepMS, now - last);
      last = now;
      const next = Math.min(1, elapsed / flightMS);
      setProgress(next);

      if (next < 1) {
        raf = requestAnimationFrame(loop);
        return;
      }

      onLandedRef.current();
    };

    raf = requestAnimationFrame(loop);

    return () => cancelAnimationFrame(raf);
  }, [flying]);

  const frame = markFrame(layout.markRest, layout.markLanded, progress);
  const { box } = frame;

  return (
    <box className="setupMark" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      <box className="setupMarkLayer" style={{ opacity: frame.opacity }}>
        <Wordmark className="setupMarkWordmark" animate={false} />
      </box>
      <box className="setupMarkLayer" style={{ opacity: frame.glow }}>
        <Wordmark className="setupMarkWordmark setupMarkWordmarkGlow" animate={false} />
      </box>
    </box>
  );
}
