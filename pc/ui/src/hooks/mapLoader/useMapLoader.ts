import { createContext, useContext } from "react";
import type { TMapLoader } from "@/types/mapLoader";

export const MapLoaderContext = createContext<TMapLoader | null>(null);

export function useMapLoader(): TMapLoader {
  const mapLoader = useContext(MapLoaderContext);
  if (!mapLoader) throw new Error("useMapLoader: no MapLoaderProvider above this part");

  return mapLoader;
}
