import { useAppBridge } from "@/bridge/useAppBridge";
import { EDispatchType, ELogLevel } from "@/types/bridge";

const send = (level: ELogLevel, values: unknown[]): void => {
  const bridge = useAppBridge();
  bridge.dispatch({
    type: EDispatchType.Log,
    level,
    values,
  });
};

export const Log = {
  debug: (...values: unknown[]) => send(ELogLevel.Debug, values),
  info: (...values: unknown[]) => send(ELogLevel.Info, values),
  warn: (...values: unknown[]) => send(ELogLevel.Warn, values),
  error: (...values: unknown[]) => send(ELogLevel.Error, values),
};
