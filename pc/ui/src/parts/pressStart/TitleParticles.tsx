import { memo, useEffect, useRef, useState } from "react";
import type { CrNodeHandle } from "creact";
import type { TTitleParticle } from "@/types/pressStart";
import { hasDirectEngine, setDirectProps } from "@/engine/directProps";
import { useViewport } from "@/hooks";
import { particleTransform, spawnParticle, stepParticle } from "./particleMotion";
import { pressStartLayout } from "./pressStartLayout";
import "./titleParticles.css";

const particleCount = 30;
const maxStepMS = 100;
const emeraldColor = "#5bcfaf"; // Leave here for now since i expect this to get a better place once theming code isin
const goldColor = "#c9a84c";

export const TitleParticles = memo(function TitleParticles() {
  const screen = useViewport();
  const scale = pressStartLayout(screen).u;
  const particlesRef = useRef<TTitleParticle[]>([]);

  if (particlesRef.current.length !== particleCount) {
    particlesRef.current = Array.from({ length: particleCount }, () => spawnParticle(screen, scale, false));
  }

  const handlesRef = useRef<(CrNodeHandle | null)[]>([]);
  const [, setRevision] = useState(0);

  useEffect(() => {
    const direct = hasDirectEngine();
    let raf = 0;
    let last = 0;

    const loop = (now: number): void => {
      const dt = last === 0 ? 0 : Math.min(maxStepMS, now - last);
      last = now;
      const particles = particlesRef.current;

      for (let i = 0; i < particles.length; i++) {
        const particle = stepParticle(particles[i]!, dt, screen, scale);
        particles[i] = particle;
        if (direct) {
          setDirectProps(
            handlesRef.current[i] ?? null,
            `{"transform":"${particleTransform(particle)}","opacity":${particle.opacity.toFixed(3)}}`,
          );
        }
      }

      if (!direct) setRevision((r) => (r + 1) & 0xffff);
      raf = requestAnimationFrame(loop);
    };

    raf = requestAnimationFrame(loop);

    return () => cancelAnimationFrame(raf);
  }, [screen, scale]);

  return (
    <box className="titleParticles">
      {particlesRef.current.map((particle, i) => (
        <box
          key={i}
          ref={(handle: CrNodeHandle | null) => {
            handlesRef.current[i] = handle;
          }}
          className="titleParticle"
          style={{
            width: particle.size,
            height: particle.size,
            borderRadius: particle.size,
            backgroundColor: particle.emerald ? emeraldColor : goldColor,
            opacity: particle.opacity,
            transform: particleTransform(particle),
          }}
        />
      ))}
    </box>
  );
});
