import type { IIconProps } from "@/types/icons";

export function ArrowUp({ size, className }: IIconProps) {
  return (
    <svg className={className} viewBox="0 0 24 24" style={{ width: size, height: size }}>
      <path d="M 3 17 L 12 5 L 21 17 Z" fill="rgba(30, 26, 16, 0.55)" stroke="#f1e6c4" strokeWidth={1.6} strokeLinejoin="round" />
    </svg>
  );
}
