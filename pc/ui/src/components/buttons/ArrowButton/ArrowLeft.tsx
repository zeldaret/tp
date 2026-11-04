import type { IArrowIconProps } from "@/types/buttons";

export function ArrowLeft({ size }: IArrowIconProps) {
  return (
    <svg viewBox="0 0 24 24" style={{ width: size, height: size }}>
      <path d="M 17 3 L 5 12 L 17 21 Z" fill="rgba(30, 26, 16, 0.55)" stroke="#f1e6c4" strokeWidth={1.6} strokeLinejoin="round" />
    </svg>
  );
}
