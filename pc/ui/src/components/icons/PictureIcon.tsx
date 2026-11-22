import type { IToggleIconProps } from "@/types/icons";

export function PictureIcon({ size, color, off }: IToggleIconProps) {
  return (
    <svg viewBox="0 0 24 24" style={{ width: size, height: size }}>
      <path d="M 3.5 5 L 20.5 5 L 20.5 19 L 3.5 19 Z" fill="none" stroke={color} strokeWidth={1.6} strokeLinejoin="round" />
      <path d="M 3.5 17 L 9 11.5 L 13 15.5 L 15.5 13 L 20.5 18" fill="none" stroke={color} strokeWidth={1.6} strokeLinejoin="round" />
      <path d="M 14.5 9 A 1.5 1.5 0 1 0 17.5 9 A 1.5 1.5 0 1 0 14.5 9 Z" fill={color} />
      {off && <path d="M 3 3 L 21 21" fill="none" stroke={color} strokeWidth={1.8} strokeLinecap="round" />}
    </svg>
  );
}
