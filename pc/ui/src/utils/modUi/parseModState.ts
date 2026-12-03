import type { TModState } from "@/types/modUi";

export function parseModState(json: string | undefined): TModState {
  if (!json) return {};

  try {
    return JSON.parse(json);
  } catch {
    return {};
  }
}
