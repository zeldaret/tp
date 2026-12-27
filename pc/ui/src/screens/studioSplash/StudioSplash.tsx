import { useCallback, useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery, ETrack } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { ERoute } from "@/types/router";
import { EUpdatePhase } from "@/types/updates";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useMusic, useTimeout, useUiScale, useWarmFrame } from "@/hooks";
import { useUpdater } from "@/hooks/updates/useUpdater";
import { useRouter } from "@/router/routerContext";
import { Wordmark } from "@/components/branding/Wordmark";
import { WORDMARK_DURATION_MS } from "@/components/branding/wordmarkGeometry";
import { studioMarkLayout } from "@/utils/branding/studioMark";
import "./studioSplash.css";

const HOLD_MS = 3500;
const FADE_OUT_MS = 900;
const bellsStartMS = 36000;
const splashStartMS = 7800;

export function StudioSplash() {
  const router = useRouter();
  const bridge = useAppBridge();
  const boot = useBridgeQuery(bridge, EBridgeQuery.BootState);
  const updater = useUpdater();
  const arrived = router.from === ERoute.Setup;
  const warm = useWarmFrame();
  const layout = studioMarkLayout(useUiScale());
  const [written, setWritten] = useState(arrived);
  const [leaving, setLeaving] = useState(false);

  const leave = (): void => setLeaving(true);

  const nextRoute = (): ERoute => {
    if (boot.data?.playStyleChosen === false) return ERoute.FirstRun;

    return updater.state?.phase === EUpdatePhase.Available ? ERoute.UpdatePrompt : ERoute.Title;
  };

  const finish = (): void => router.replace(nextRoute());

  const markWritten = useCallback(() => setWritten(true), []);

  useMusic(arrived ? ETrack.Bells : ETrack.Splash, { startMs: arrived ? bellsStartMS : splashStartMS });

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.InputConfirm) leave();
  });

  useTimeout(leave, arrived ? WORDMARK_DURATION_MS + HOLD_MS : HOLD_MS, written && warm);
  useTimeout(finish, FADE_OUT_MS, leaving);

  return (
    <box className="studioSplash" onClick={leave}>
      <box className={arrived ? "studioSplashContent" : "studioSplashContent studioSplashContentIn"}>
        <text
          className={arrived ? "studioSplashBy studioSplashByIn" : "studioSplashBy"}
          style={{ fontSize: layout.byFont, letterSpacing: layout.bySpacing, lineHeight: `${layout.byHeight}px` }}
        >
          A PRODUCTION BY
        </text>
        <box style={{ width: layout.mark.width, height: layout.mark.height, marginTop: layout.byGap }}>
          <Wordmark className="studioSplashWordmark" animate={!arrived} onWritten={markWritten} />
        </box>
      </box>
      {leaving && <box className="studioSplashBlackout" />}
    </box>
  );
}
