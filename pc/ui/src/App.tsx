import { useCallback, useState } from "react";
import { EDispatchType, EStartMode } from "@/types/bridge";
import { EBootStage } from "@/types/app";
import { useAppBridge } from "@/bridge/useAppBridge";
import { RainfallSplash } from "@/screens/rainfallSplash/RainfallSplash";
import { StudioSplash } from "@/screens/studioSplash/StudioSplash";

export function App() {
  const bridge = useAppBridge();
  const [stage, setStage] = useState(EBootStage.Rainfall);

  const showStudio = useCallback(() => setStage(EBootStage.Studio), []);

  const handOff = useCallback(() => {
    bridge.dispatch({ type: EDispatchType.GameStart, mode: EStartMode.New });
    setStage(EBootStage.Done);
  }, [bridge]);

  if (stage === EBootStage.Rainfall) return <RainfallSplash onFinish={showStudio} />;
  if (stage === EBootStage.Studio) return <StudioSplash onFinish={handOff} />;
  return null;
}
