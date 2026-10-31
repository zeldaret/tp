import { useEffect, useState } from "react";
import { EDispatchType, ETrack } from "@/types/bridge";
import { ERoute } from "@/types/router";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useAnyKey, useReadyAfter, useUiScale, useUiSound } from "@/hooks";
import { useRouter } from "@/router/routerContext";
import { Backdrop } from "@/components/backgrounds/Backdrop";
import { TitleFooter } from "@/parts/pressStart/TitleFooter";
import { TitleLockup } from "@/parts/pressStart/TitleLockup";
import { TitleParticles } from "@/parts/pressStart/TitleParticles";
import { pressStartLayout } from "@/parts/pressStart/pressStartLayout";
import "./pressStart.css";

const inputDelayMS = 500;
const bellFadeMS = 500;

function baseClassName(leaving: boolean, fromMenu: boolean): string {
  if (leaving) return "pressStartLayer pressStartBase pressStartFadeOut";
  if (fromMenu) return "pressStartLayer pressStartBase pressStartFadeIn";

  return "pressStartLayer pressStartBase";
}

export function PressStart() {
  const bridge = useAppBridge();
  const router = useRouter();
  const { leaving, entering } = router;
  const { screen, scale } = useUiScale();
  const sound = useUiSound();
  const ready = useReadyAfter(inputDelayMS);
  const [fromMenu] = useState(entering);
  const layout = pressStartLayout(screen, scale);
  const listening = ready && !leaving && !entering;

  useEffect(() => {
    bridge.dispatch({ type: EDispatchType.AudioPlay, track: ETrack.Bells });
  }, [bridge]);

  useEffect(() => {
    if (!leaving) return;

    sound.click();
    bridge.dispatch({ type: EDispatchType.AudioStop, track: ETrack.Bells, fadeMs: bellFadeMS });
  }, [leaving, bridge, sound]);

  const start = (): void => router.go(ERoute.Menu);

  useAnyKey(listening, start);

  return (
    <box
      className={leaving ? "pressStart pressStartLeaving" : "pressStart"}
      onClick={() => {
        if (listening) start();
      }}
    >
      <box className={baseClassName(leaving, fromMenu)}>
        <Backdrop screen={screen} bright />
      </box>
      <box className={leaving ? "pressStartLayer pressStartParticlesOut" : "pressStartLayer pressStartParticlesIn"}>
        <TitleParticles />
      </box>
      <TitleLockup layout={layout} raised={leaving} startRaised={fromMenu} onSettle={router.settle} />
      <TitleFooter layout={layout} leaving={leaving} promptVisible={listening || leaving} />
    </box>
  );
}
