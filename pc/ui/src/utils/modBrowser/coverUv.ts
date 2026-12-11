export function coverUv(imageRatio: number, boxRatio: number): [number, number, number, number] {
  if (imageRatio > boxRatio) {
    const visible = boxRatio / imageRatio;
    const left = (1 - visible) / 2;
    return [left, 0, left + visible, 1];
  }

  const visible = imageRatio / boxRatio;
  const top = (1 - visible) / 2;
  return [0, top, 1, top + visible];
}
