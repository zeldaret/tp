import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import type { TScreenshot } from "@/types/screenshots";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useScreenshots(): TScreenshot[] | null {
  const bridge = useAppBridge();
  const query = useBridgeQuery(bridge, EBridgeQuery.ScreenshotsList);
  const [pushed, setPushed] = useState<TScreenshot[] | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.ScreenshotsChanged) setPushed(event.files);
  });

  return pushed ?? query.data;
}
