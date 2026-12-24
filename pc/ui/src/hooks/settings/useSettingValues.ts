import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery, EDispatchType } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import type { TSettingValue, TSettingValues, TSettingValueStore } from "@/types/settings";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useSettingValues(): TSettingValueStore {
  const bridge = useAppBridge();
  const stored = useBridgeQuery(bridge, EBridgeQuery.SettingsValues);
  const [changed, setChanged] = useState<TSettingValues>({});

  const remember = (id: string, value: TSettingValue): void => setChanged((current) => ({ ...current, [id]: value }));

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.SettingChanged) remember(event.id, event.value);
  });

  const set = (id: string, value: TSettingValue): void => {
    remember(id, value);
    bridge.dispatch({ type: EDispatchType.SettingSet, id, value });
  };

  return { values: { ...stored.data, ...changed }, set };
}
