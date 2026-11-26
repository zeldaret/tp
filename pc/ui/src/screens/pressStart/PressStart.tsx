import { useEffect, useState } from "react";
import { ETrack } from "@/types/bridge";
import { ERoute } from "@/types/router";
import { useAnyKey, useMusic, useReadyAfter, useUiScale, useUiSound } from "@/hooks";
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
  const router = useRouter();
  const { leaving, entering } = router;
  const { screen, scale } = useUiScale();
  const sound = useUiSound();
  const ready = useReadyAfter(inputDelayMS);
  const [fromMenu] = useState(entering);
  const layout = pressStartLayout(screen, scale);
  const listening = ready && !leaving && !entering;

  useMusic(ETrack.Rain);
  useMusic(ETrack.Bells, { fadeMs: bellFadeMS, enabled: !leaving });

  useEffect(() => {
    if (leaving) sound.click();
  }, [leaving, sound]);

  const start = (): void => router.go(ERoute.MainMenu);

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
