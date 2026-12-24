import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery, EDispatchType, ESystemTarget } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import type { TTheme, TThemes } from "@/types/themes";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useThemes(): TThemes {
  const bridge = useAppBridge();
  const listed = useBridgeQuery(bridge, EBridgeQuery.ThemesList);
  const [pushed, setPushed] = useState<TTheme[] | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.ThemesChanged) setPushed(event.themes);
  });

  return {
    themes: pushed ?? listed.data ?? null,
    select: (id) => bridge.dispatch({ type: EDispatchType.ThemeSelect, id }),
    reload: () => bridge.dispatch({ type: EDispatchType.ThemesRescan }),
    openFolder: () => bridge.dispatch({ type: EDispatchType.SystemOpen, target: ESystemTarget.Themes }),
  };
}
