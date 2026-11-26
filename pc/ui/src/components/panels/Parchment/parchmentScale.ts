import { createContext, useContext } from "react";
import type { TParchmentScale } from "@/types/panels";

export const ParchmentScale = createContext<TParchmentScale | null>(null);

export function useParchmentScale(): TParchmentScale {
  const scale = useContext(ParchmentScale);
  if (!scale) throw new Error("Parchment parts must be used inside a Parchment");

  return scale;
}
