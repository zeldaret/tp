import type { TViewport } from "@/types/engine";
import type { TTitleParticle } from "@/types/pressStart";

const EMERALD_SHARE = 0.4;
const FADE_IN_PX = 220;
const FADE_OUT_PX = 180;

export function spawnParticle(screen: TViewport, scale: number, fromBottom: boolean): TTitleParticle {
  return {
    x: Math.random() * screen.width,
    y: fromBottom ? screen.height + 10 : Math.random() * screen.height,
    vx: (Math.random() - 0.5) * 0.012 * scale,
    vy: -(0.012 + Math.random() * 0.022) * scale,
    size: Math.max(1, Math.round((1.2 + Math.random() * 2) * scale)),
    opacity: 0,
    phase: Math.random(),
    emerald: Math.random() < EMERALD_SHARE,
  };
}

export function stepParticle(particle: TTitleParticle, dtMs: number, screen: TViewport, scale: number): TTitleParticle {
  const x = particle.x + particle.vx * dtMs;
  const y = particle.y + particle.vy * dtMs;
  if (y < -20) return { ...spawnParticle(screen, scale, true), size: particle.size, emerald: particle.emerald };

  const phase = particle.phase + dtMs * 0.0006;
  const fadeIn = Math.min(1, (screen.height - y) / (FADE_IN_PX * scale));
  const fadeOut = Math.min(1, y / (FADE_OUT_PX * scale));
  const pulse = 0.45 + 0.4 * Math.sin(phase * Math.PI * 2);

  return {
    ...particle,
    x: x < -20 ? screen.width + 10 : x > screen.width + 20 ? -10 : x,
    y,
    phase,
    opacity: Math.max(0, Math.min(0.85, fadeIn * fadeOut * pulse)),
  };
}

export function particleTransform(particle: TTitleParticle): string {
  return `translate(${Math.round(particle.x)}px, ${Math.round(particle.y)}px)`;
}
