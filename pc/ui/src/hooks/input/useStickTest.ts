import { useEffect, useState } from "react";
import { EDispatchType } from "@/types/bridge";
import { useAppBridge } from "@/bridge/useAppBridge";

export type TStickTest = {
  testing: boolean;
  setTesting: (testing: boolean) => void;
};

export function useStickTest(): TStickTest {
  const bridge = useAppBridge();
  const [testing, setState] = useState(false);

  const setTesting = (next: boolean): void => {
    bridge.dispatch({ type: EDispatchType.InputSticksTest, active: next });
    setState(next);
  };

  useEffect(() => () => bridge.dispatch({ type: EDispatchType.InputSticksTest, active: false }), []);

  return { testing, setTesting };
}
