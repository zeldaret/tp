import { useCallback, useEffect, useState, type ComponentType } from "react";
import React from "react";
import { useBridgeEvent } from "creact";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeEvent, EBridgeQuery, EDispatchType } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { bindModReact } from "@/utils/modUi/bindModReact";
import { evalModBundle } from "@/utils/modUi/evalModBundle";
import { parseModState } from "@/utils/modUi/parseModState";

bindModReact(React);

type TPopupEntry = {
  modId: string;
  component: ComponentType<any>;
};

export function ModPopupHost() {
  const bridge = useAppBridge();
  const [active, setActive] = useState<Map<string, TPopupEntry>>(new Map());
  const [states, setStates] = useState<Record<string, Record<string, unknown>>>({});

  const emit = useCallback(
    (modId: string, action: string, data?: unknown) => {
      bridge.dispatch({ type: EDispatchType.ModUiEmit, modId, action, data });
    },
    [bridge],
  );

  const loadBundle = useCallback(
    async (modId: string) => {
      try {
        const res = await bridge.query(EBridgeQuery.ModUiPopupBundle, { modId });
        if (!res?.ok || !res.bundle) return;

        const entry = evalModBundle(res.bundle, modId, "popup");
        if (!entry) return;

        setActive((prev) => {
          const next = new Map(prev);
          next.set(modId, { modId, component: entry.Panel });
          return next;
        });

        const stateRes = await bridge.query(EBridgeQuery.ModUiState, { modId });
        setStates((prev) => ({ ...prev, [modId]: parseModState(stateRes?.state) }));
      } catch {
        /* ignore */
      }
    },
    [bridge],
  );

  useEffect(() => {
    void bridge.query(EBridgeQuery.ModUiPopupActive, undefined as any).then((res) => {
      for (const modId of res?.popups ?? []) void loadBundle(modId);
    });
  }, [bridge, loadBundle]);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.ModUiPopupShow) void loadBundle(event.modId);
    else if (event.type === EBridgeEvent.ModUiPopupHide) {
      setActive((prev) => {
        if (!prev.has(event.modId)) return prev;
        const next = new Map(prev);
        next.delete(event.modId);
        return next;
      });
    } else if (event.type === EBridgeEvent.ModUiState) {
      setStates((prev) => ({ ...prev, [event.modId]: parseModState(event.state) }));
    }
  });

  if (active.size === 0) return null;

  return (
    <>
      {Array.from(active.values()).map(({ modId, component: Popup }) => (
        <Popup key={modId} modId={modId} state={states[modId] ?? {}} emit={(action: string, data?: unknown) => emit(modId, action, data)} />
      ))}
    </>
  );
}
