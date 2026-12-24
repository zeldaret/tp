import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { useSettings, useUiScale } from "@/hooks";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeEvent, EBridgeQuery } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import "./fpsCounter.css";

export function FpsCounter() {
  const { px } = useUiScale();
  const bridge = useAppBridge();
  const settings = useSettings();
  const boot = useBridgeQuery(bridge, EBridgeQuery.BootState);
  const [inGame, setInGame] = useState<boolean>(() => boot.data?.phase === "game");
  const [fps, setFps] = useState<number | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.Fps) {
      setFps(event.fps);
    } else if (event.type === EBridgeEvent.Phase) {
      setInGame(event.phase === "game");
    }
  });

  const isGamePhase = inGame || boot.data?.phase === "game";
  const enabled = Boolean(settings.values["display.fps_counter"]);
  if (!enabled || !isGamePhase || fps === null) {
    return null;
  }

  return (
    <box
      className="fpsCounter"
      style={{
        top: px(16),
        right: px(24),
      }}
    >
      <text className="fpsCounterText" style={{ fontSize: px(15) }}>
        {fps} fps
      </text>
    </box>
  );
}
