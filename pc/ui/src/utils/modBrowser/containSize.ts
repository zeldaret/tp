import type { TImageSize } from "@/types/modBrowser";

export function containSize(imageRatio: number, width: number, height: number): TImageSize {
  if (imageRatio > width / height) return { width, height: Math.round(width / imageRatio) };

  return { width: Math.round(height * imageRatio), height };
}
