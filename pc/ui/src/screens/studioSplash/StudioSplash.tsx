import { useCallback, useEffect, useState } from "react";
import { useBridgeEvent } from "creact";
import { EBridgeEvent, EDispatchType, ETrack } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { ERoute } from "@/types/router";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useTimeout } from "@/hooks";
import { useRouter } from "@/router/routerContext";
import { Wordmark } from "@/components/branding/Wordmark";
import "./studioSplash.css";

const HOLD_MS = 1400;
const FADE_OUT_MS = 900;

export function StudioSplash() {
  const bridge = useAppBridge();
  const router = useRouter();
  const [written, setWritten] = useState(false);
  const [leaving, setLeaving] = useState(false);

  const leave = (): void => setLeaving(true);

  const finish = (): void => {
    bridge.dispatch({ type: EDispatchType.AudioPlay, track: ETrack.Rain });
    router.replace(ERoute.Title);
  };

  const markWritten = useCallback(() => setWritten(true), []);

  useEffect(() => () => bridge.dispatch({ type: EDispatchType.AudioStop, track: ETrack.Splash }), [bridge]);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.InputConfirm) leave();
  });

  useTimeout(leave, HOLD_MS, written);
  useTimeout(finish, FADE_OUT_MS, leaving);

  return (
    <box className="studioSplash" onClick={leave}>
      <box className="studioSplashContent">
        <text className="studioSplashBy">A PRODUCTION BY</text>
        <Wordmark className="studioSplashWordmark" onWritten={markWritten} />
      </box>
      {leaving && <box className="studioSplashBlackout" />}
    </box>
  );
}
