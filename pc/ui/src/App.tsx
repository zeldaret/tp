import { useCallback, useState } from "react";
import { EDispatchType, EStartMode } from "@/types/bridge";
import { useAppBridge } from "@/bridge/useAppBridge";
import { RainfallSplash } from "@/screens/rainfallSplash/RainfallSplash";

export function App() {
  const bridge = useAppBridge();
  const [handedOff, setHandedOff] = useState(false);

  const handOff = useCallback(() => {
    bridge.dispatch({ type: EDispatchType.GameStart, mode: EStartMode.New });
    setHandedOff(true);
  }, [bridge]);

  return handedOff ? null : <RainfallSplash onFinish={handOff} />;
}
