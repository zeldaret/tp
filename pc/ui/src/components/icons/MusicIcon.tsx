import type { IToggleIconProps } from "@/types/icons";

export function MusicIcon({ size, color, off }: IToggleIconProps) {
  return (
    <svg viewBox="0 0 24 24" style={{ width: size, height: size }}>
      <path d="M 9 17.5 L 9 5.5 L 19 3.5 L 19 15.5" fill="none" stroke={color} strokeWidth={1.8} strokeLinecap="round" strokeLinejoin="round" />
      <path d="M 4 17.5 A 2.5 2.5 0 1 0 9 17.5 A 2.5 2.5 0 1 0 4 17.5 Z" fill={color} />
      <path d="M 14 15.5 A 2.5 2.5 0 1 0 19 15.5 A 2.5 2.5 0 1 0 14 15.5 Z" fill={color} />
      {off && <path d="M 3 3 L 21 21" fill="none" stroke={color} strokeWidth={1.8} strokeLinecap="round" />}
    </svg>
  );
}
