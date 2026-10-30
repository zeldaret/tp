import { useCallback, useEffect, useRef, useState } from "react";
import { useBridgeEvent } from "creact";
import { EBridgeEvent, EDispatchType } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { useAppBridge } from "@/bridge/useAppBridge";
import { Wordmark } from "@/parts/studioSplash/Wordmark";
import "./studioSplash.css";

const HOLD_MS = 1400;
const FADE_OUT_MS = 900;

export interface IStudioSplashProps {
  onFinish: () => void;
}

export function StudioSplash({ onFinish }: IStudioSplashProps) {
  const bridge = useAppBridge();
  const [written, setWritten] = useState(false);
  const [leaving, setLeaving] = useState(false);
  const finishedRef = useRef(false);

  const leave = useCallback(() => setLeaving(true), []);
  const markWritten = useCallback(() => setWritten(true), []);

  useEffect(() => () => bridge.dispatch({ type: EDispatchType.AudioStop }), [bridge]);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.InputConfirm) leave();
  });

  useEffect(() => {
    if (!written) return;
    const hold = setTimeout(leave, HOLD_MS);
    return () => clearTimeout(hold);
  }, [written, leave]);

  useEffect(() => {
    if (!leaving) return;
    const fade = setTimeout(() => {
      if (finishedRef.current) return;
      finishedRef.current = true;
      onFinish();
    }, FADE_OUT_MS);
    return () => clearTimeout(fade);
  }, [leaving, onFinish]);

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
