import { useId } from "react";

const HEART_PATH =
  "M12 22C11.5 22 11 21.8 10.6 21.5C5.2 17.4 1 13.8 1 8.9C1 5.4 3.7 2.6 7 2.6C9.2 2.6 11 3.8 12 5.5C13 3.8 14.8 2.6 17 2.6C20.3 2.6 23 5.4 23 8.9C23 13.8 18.8 17.4 13.4 21.5C13 21.8 12.5 22 12 22Z";

export interface IGlossyHeartProps {
  size: number;
}

// TODO This is just some modified OSS heart svg. would be nice if we can replace with something prettier

export function GlossyHeart({ size }: IGlossyHeartProps) {
  const id = useId().replace(/[^a-z0-9]/gi, "");

  return (
    <svg
      viewBox="0 0 24 24"
      style={{ width: size, height: size, filter: `drop-shadow(0 ${size * 0.06}px ${size * 0.08}px rgba(0, 0, 0, 0.55))` }}
    >
      <defs>
        <radialGradient id={`glossyHeart${id}`} cx="0.36" cy="0.32" r="0.78">
          <stop offset="0" stopColor="#ffd2cc" />
          <stop offset="0.35" stopColor="#ff7b74" />
          <stop offset="0.75" stopColor="#e2363b" />
          <stop offset="1" stopColor="#a5141d" />
        </radialGradient>
      </defs>
      <path d={HEART_PATH} fill={`url(#glossyHeart${id})`} />
      <path d="M5.6 6.4C6.9 5 9 5.3 10 6.7" fill="none" stroke="rgba(255, 255, 255, 0.75)" strokeWidth={1.3} strokeLinecap="round" />
    </svg>
  );
}
