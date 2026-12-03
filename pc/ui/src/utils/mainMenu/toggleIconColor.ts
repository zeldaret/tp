export function toggleIconColor(focused: boolean, on: boolean): string {
  if (focused) return on ? "#fbf3dc" : "rgba(239, 230, 204, 0.75)";

  return on ? "rgba(239, 230, 204, 0.45)" : "rgba(239, 230, 204, 0.28)";
}
