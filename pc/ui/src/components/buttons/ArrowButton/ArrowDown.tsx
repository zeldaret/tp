import type { IArrowIconProps } from "@/types/buttons";

export function ArrowDown({ size }: IArrowIconProps) {
  return (
    <svg viewBox="0 0 24 24" style={{ width: size, height: size }}>
      <path d="M 3 7 L 12 19 L 21 7 Z" fill="rgba(30, 26, 16, 0.55)" stroke="#f1e6c4" strokeWidth={1.6} strokeLinejoin="round" />
    </svg>
  );
}
