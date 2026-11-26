export function frameLabelColor(lit: boolean, danger: boolean): string {
  if (danger) return lit ? "#e79a88" : "#c07a6c";

  return lit ? "#fbf3dc" : "#d9cfb2";
}
