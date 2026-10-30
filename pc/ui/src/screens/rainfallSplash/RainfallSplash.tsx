import { useCallback, useEffect, useRef } from "react";
import { useBridgeEvent } from "creact";
import { EBridgeEvent, EDispatchType, ETrack } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useWarmFrame } from "@/hooks/useWarmFrame";
import { Rain } from "@/parts/rainfallSplash/Rain";
import { SquaresL } from "@/parts/rainfallSplash/SquaresL";
import "./rainfallSplash.css";

const AUDIO_DELAY_MS = 200;
const FADE_IN_MS = 1000;
const HOLD_MS = 8000;
const RAIN_COUNT = 180;

export interface IRainfallSplashProps {
  onFinish: () => void;
}

export function RainfallSplash({ onFinish }: IRainfallSplashProps) {
  const bridge = useAppBridge();
  const warm = useWarmFrame();
  const finishedRef = useRef(false);

  const finish = useCallback(() => {
    if (finishedRef.current) return;
    finishedRef.current = true;
    onFinish();
  }, [onFinish]);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.InputConfirm) finish();
  });

  useEffect(() => () => bridge.dispatch({ type: EDispatchType.AudioStop }), [bridge]);

  useEffect(() => {
    if (!warm) return;
    const audio = setTimeout(() => bridge.dispatch({ type: EDispatchType.AudioPlay, track: ETrack.Splash }), AUDIO_DELAY_MS);
    const hold = setTimeout(finish, HOLD_MS);
    return () => {
      clearTimeout(audio);
      clearTimeout(hold);
    };
  }, [warm, bridge, finish]);

  return (
    <box className="rainfallSplash" onClick={finish}>
      <Rain count={RAIN_COUNT} />
      <box className="rainfallSplashVignette" />
      {warm && (
        <box className="rainfallSplashLogo">
          <text className="rainfallSplashMadeWith">MADE WITH</text>
          <box className="rainfallSplashWordmark">
            {/* inb4 "omg typo!!" */}
            <text className="rainfallSplashName">RAINFAL</text>
            <box className="rainfallSplashMark">
              <SquaresL unit={18} tilt={8} fallInDelayMs={FADE_IN_MS + 250} fallInDurationMs={1100} />
            </box>
          </box>
        </box>
      )}
      {warm && <box className="rainfallSplashBlackout" />}
    </box>
  );
}
