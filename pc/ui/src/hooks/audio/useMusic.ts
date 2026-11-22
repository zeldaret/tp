import { createContext, useContext, useEffect } from "react";
import type { ETrack } from "@/types/bridge";
import type { TMusic, TMusicRequest } from "@/types/music";

export const MusicContext = createContext<TMusic | null>(null);

export function useMusicControl(): TMusic {
  const music = useContext(MusicContext);
  if (!music) throw new Error("useMusicControl: no MusicProvider above this component");

  return music;
}

export function useMusic(track: ETrack, { delayMs, startMs, fadeMs, enabled = true }: TMusicRequest = {}): void {
  const music = useMusicControl();

  useEffect(() => {
    if (!enabled) return;

    return music.request(track, { delayMs, startMs, fadeMs });
  }, [music, track, delayMs, startMs, fadeMs, enabled]);
}
