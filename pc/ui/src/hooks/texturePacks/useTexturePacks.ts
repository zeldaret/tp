import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import type { TTexturePacks } from "@/types/texturePacks";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useTexturePacks(): TTexturePacks | null {
  const bridge = useAppBridge();
  const list = useBridgeQuery(bridge, EBridgeQuery.TexturePacksList);
  const state = useBridgeQuery(bridge, EBridgeQuery.TexturePacksState);
  const [pushed, setPushed] = useState<TTexturePacks | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.TexturePacksChanged) {
      setPushed({ packs: event.packs, enabled: event.enabled, textureCount: event.textureCount });
    }
  });

  if (pushed) return pushed;
  if (!list.data || !state.data) return null;

  return { packs: list.data, ...state.data };
}
