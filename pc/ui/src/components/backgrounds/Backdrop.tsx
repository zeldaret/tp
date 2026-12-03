import type { TViewport } from "@/types/engine";
import { ScreenshotBackdrop } from "./ScreenshotBackdrop";
import "./backdrop.css";

// TODO: This is a very simple simple backdrop that currently acts as a background for TPHD style. having a proper artwork would be nicer

const MOTTLES = [
  { x: 0.18, y: 0.32, w: 0.55, h: 0.7, a: 0.32 },
  { x: 0.78, y: 0.24, w: 0.5, h: 0.6, a: 0.22 },
  { x: 0.62, y: 0.78, w: 0.6, h: 0.55, a: 0.26 },
  { x: 0.3, y: 0.86, w: 0.45, h: 0.4, a: 0.16 },
];

const RINGS = [0.36, 0.52, 0.7, 0.9];

export interface IBackdropProps {
  screen: TViewport;
  bright?: boolean;
  screenshots?: boolean;
}

export function Backdrop({ screen, bright = false, screenshots = false }: IBackdropProps) {
  const base = Math.max(screen.width, screen.height);
  const haloWidth = screen.width * 1.1;
  const haloHeight = screen.height * 1.15;

  return (
    <box className="backdrop">
      {screenshots && <ScreenshotBackdrop screen={screen} />}
      {MOTTLES.map((mottle, i) => (
        <box
          key={i}
          className="backdropMottle"
          style={{
            left: (mottle.x - mottle.w / 2) * screen.width,
            top: (mottle.y - mottle.h / 2) * screen.height,
            width: mottle.w * screen.width,
            height: mottle.h * screen.height,
            background: `radial-gradient(ellipse at center, rgba(96, 86, 52, ${mottle.a}) 0%, rgba(60, 54, 32, ${mottle.a * 0.45}) 45%, rgba(0, 0, 0, 0) 72%)`,
          }}
        />
      ))}
      {RINGS.map((ring, i) => {
        const size = Math.round(ring * base);

        return (
          <box
            key={i}
            className="backdropRing"
            style={{
              left: Math.round(screen.width / 2 - size / 2),
              top: Math.round(screen.height / 2 - size / 2),
              width: size,
              height: size,
              borderRadius: size,
              borderWidth: Math.max(1, Math.round(base * 0.0012)),
            }}
          />
        );
      })}
      <box className="backdropVignette" />
      <box className={bright ? "backdropHalo backdropHaloBright" : "backdropHalo"}>
        <box
          className="backdropHaloGlow"
          style={{
            left: (screen.width - haloWidth) / 2,
            top: screen.height * 0.43 - haloHeight / 2,
            width: haloWidth,
            height: haloHeight,
          }}
        />
      </box>
    </box>
  );
}
