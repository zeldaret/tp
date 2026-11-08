import { useState } from "react";
import { EDispatchType, EStartMode, ETrack } from "@/types/bridge";
import { EFirstRunStep } from "@/types/firstRun";
import type { EPlayStyle } from "@/types/firstRun";
import { ERoute } from "@/types/router";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useMusic, useUiScale } from "@/hooks";
import { useStartGame } from "@/hooks/mainMenu";
import { MenuLayout } from "@/layouts/menu/MenuLayout";
import { useRouter } from "@/router/routerContext";
import { ModsStep } from "@/parts/firstRun/ModsStep";
import { firstRunLayout } from "@/parts/firstRun/firstRunLayout";
import { PlayStyleStep } from "@/parts/firstRun/PlayStyleStep";

const officialModsReady = false;

export function FirstRun() {
  const router = useRouter();
  const bridge = useAppBridge();
  const startGame = useStartGame();
  const layout = firstRunLayout(useUiScale());
  const [step, setStep] = useState(EFirstRunStep.PlayStyle);

  useMusic(ETrack.Rain);
  useMusic(ETrack.Bells);

  const choosePlayStyle = (style: EPlayStyle, menuEnabled: boolean): void => {
    bridge.dispatch({ type: EDispatchType.PlayStyleChoose, style, menuEnabled });
    if (!menuEnabled) startGame({ mode: EStartMode.New });
    else if (officialModsReady) setStep(EFirstRunStep.Mods);
    else router.replace(ERoute.Title);
  };

  return (
    <MenuLayout intro={false}>
      {step === EFirstRunStep.PlayStyle ? (
        <PlayStyleStep layout={layout} onDone={choosePlayStyle} />
      ) : (
        <ModsStep layout={layout} onBack={() => setStep(EFirstRunStep.PlayStyle)} onDone={() => router.replace(ERoute.Title)} />
      )}
    </MenuLayout>
  );
}
