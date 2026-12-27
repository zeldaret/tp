import { useRef } from "react";
import { useBridgeEvent } from "@getcreact/creact";
import { EBridgeEvent, ETrack } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { ERoute } from "@/types/router";
import { useMusic, useMusicControl, useTimeout, useUiScale, useWarmFrame } from "@/hooks";
import { useSetupState } from "@/hooks/setup/useSetupState";
import { useRouter } from "@/router/routerContext";
import { Rain } from "@/parts/rainfallSplash/Rain";
import { SquaresL } from "@/parts/rainfallSplash/SquaresL";
import "./rainfallSplash.css";

const AUDIO_DELAY_MS = 200;
const FADE_IN_MS = 1000;
const HOLD_MS = 8000;
const RAIN_COUNT = 180;

export function RainfallSplash() {
  const router = useRouter();
  const music = useMusicControl();
  const warm = useWarmFrame();
  const { px } = useUiScale();
  const setup = useSetupState();
  const finishedRef = useRef(false);

  const finish = (): void => {
    if (finishedRef.current || !setup) return;

    finishedRef.current = true;
    router.replace(setup.active ? ERoute.Setup : ERoute.Studio);
  };

  const skip = (): void => {
    if (finishedRef.current || setup?.active !== false) return;

    music.stopAll();
    finish();
  };

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.InputConfirm) skip();
  });

  useMusic(ETrack.Splash, { delayMs: AUDIO_DELAY_MS, enabled: warm });
  useTimeout(finish, HOLD_MS, warm && setup !== null);

  return (
    <box className="rainfallSplash" onClick={skip}>
      <Rain count={RAIN_COUNT} />
      <box className="rainfallSplashVignette" />
      {warm && (
        <box className="rainfallSplashLogo">
          <text className="rainfallSplashMadeWith" style={{ fontSize: px(22), letterSpacing: px(7) }}>
            MADE WITH
          </text>
          <box className="rainfallSplashWordmark" style={{ marginTop: px(6) }}>
            {/* inb4 "omg typo!!" */}
            <text className="rainfallSplashName" style={{ fontSize: px(88), letterSpacing: px(6) }}>
              RAINFAL
            </text>
            <box className="rainfallSplashMark" style={{ marginLeft: px(6), marginBottom: px(8) }}>
              <SquaresL unit={px(18)} tilt={8} fallInDelayMs={FADE_IN_MS + 250} fallInDurationMs={1100} />
            </box>
          </box>
        </box>
      )}
      {warm && <box className="rainfallSplashBlackout" />}
    </box>
  );
}
