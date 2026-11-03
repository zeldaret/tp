import { useMemo } from "react";
import type { ReactNode } from "react";
import type { TMusic, TMusicPlayer } from "@/types/music";
import { useAppBridge } from "@/bridge/useAppBridge";
import { requestTrack, stopAllTracks } from "@/engine/music";
import { MusicContext } from "@/hooks/audio/useMusic";

export interface IMusicProviderProps {
  children: ReactNode;
}

export function MusicProvider({ children }: IMusicProviderProps) {
  const bridge = useAppBridge();

  const music = useMemo<TMusic>(() => {
    const player: TMusicPlayer = { bridge, tracks: new Map() };

    return {
      request: (track, options) => requestTrack(player, track, options),
      stopAll: (fadeMs) => stopAllTracks(player, fadeMs),
    };
  }, [bridge]);

  return <MusicContext.Provider value={music}>{children}</MusicContext.Provider>;
}
