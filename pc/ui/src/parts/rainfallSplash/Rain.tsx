import { memo, useEffect, useRef, useState } from "react";
import type { CrElement } from "@getcreact/creact";
import type { TDrop } from "@/types/rain";
import { hasDirectEngine, setDirectProps } from "@/engine/directProps";
import { viewport } from "@/engine/viewport";
import "./rain.css";

const MAX_STEP = 3;
const FRAME_MS = 16.67;

function spawnDrop(): TDrop {
  const frame = viewport();
  return {
    x: Math.random() * frame.width,
    y: Math.random() * frame.height,
    length: 14 + Math.random() * 26,
    speed: 34 + Math.random() * 40,
    opacity: 0.35 + Math.random() * 0.55,
  };
}

function dropTransform(drop: TDrop): string {
  return `translate(${Math.round(drop.x)}px, ${Math.round(drop.y)}px)`;
}

interface IRainProps {
  count: number;
}

export const Rain = memo(function Rain({ count }: IRainProps) {
  const dropsRef = useRef<TDrop[]>([]);
  if (dropsRef.current.length !== count) {
    dropsRef.current = Array.from({ length: count }, spawnDrop);
  }
  const handlesRef = useRef<(CrElement | null)[]>([]);
  const [, setRevision] = useState(0);

  useEffect(() => {
    const direct = hasDirectEngine();
    let raf = 0;
    let last = 0;

    const loop = (now: number): void => {
      if (last === 0) {
        last = now;
        raf = requestAnimationFrame(loop);
        return;
      }
      const step = Math.min(MAX_STEP, (now - last) / FRAME_MS);
      last = now;
      const frame = viewport();
      const drops = dropsRef.current;
      for (let i = 0; i < drops.length; i++) {
        const drop = drops[i]!;
        drop.y += drop.speed * step;
        if (drop.y > frame.height + drop.length) {
          drop.y = -drop.length;
          drop.x = Math.random() * frame.width;
        }
        if (direct) {
          setDirectProps(handlesRef.current[i] ?? null, `{"transform":"${dropTransform(drop)}"}`);
        }
      }
      if (!direct) setRevision((r) => (r + 1) & 0xffff);
      raf = requestAnimationFrame(loop);
    };

    raf = requestAnimationFrame(loop);
    return () => cancelAnimationFrame(raf);
  }, [count]);

  return (
    <box className="rain">
      {dropsRef.current.map((drop, i) => (
        <box
          key={i}
          ref={(handle: CrElement | null) => {
            handlesRef.current[i] = handle;
          }}
          className="rainDrop"
          style={{
            height: Math.round(drop.length),
            backgroundColor: `rgba(110,120,135,${drop.opacity.toFixed(2)})`,
            transform: dropTransform(drop),
          }}
        />
      ))}
    </box>
  );
});
