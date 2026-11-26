import { useCallback, useEffect, useState } from "react";
import React from "react";
import { useBridgeEvent } from "creact";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeEvent, EBridgeQuery, EDispatchType } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";

type TPopupRegistration = {
  Panel: React.ComponentType<any>;
  title?: string;
};

type TPopupEntry = {
  modId: string;
  component: React.ComponentType<any>;
};

if (typeof globalThis !== "undefined") {
  (globalThis as any).__CREACT_REACT__ = React;
  if (!(globalThis as any).React) {
    (globalThis as any).React = React;
  }
}

export function ModPopupHost() {
  const bridge = useAppBridge();
  const [activePopups, setActivePopups] = useState<Map<string, TPopupEntry>>(new Map());
  const [states, setStates] = useState<Record<string, any>>({});

  const emit = useCallback(
    (modId: string, action: string, data?: any) => {
      bridge.dispatch({
        type: EDispatchType.ModUiEmit,
        modId,
        action,
        data,
      });
    },
    [bridge]
  );

  const loadBundle = useCallback(
    async (modId: string) => {
      try {
        let registered: TPopupRegistration | null = null;
        (globalThis as any).__cr_mod_register_popup = (id: string, entry: TPopupRegistration) => {
          if (id === modId) {
            registered = entry;
          }
        };

        const res = await bridge.query(EBridgeQuery.ModUiPopupBundle, { modId });
        if (!res?.ok || !res.bundle) {
          return;
        }

        const run = new Function(res.bundle);
        run();

        if (registered && (registered as TPopupRegistration).Panel) {
          const comp = (registered as TPopupRegistration).Panel;
          setActivePopups((prev) => {
            const next = new Map(prev);
            next.set(modId, { modId, component: comp });
            return next;
          });
        }
      } catch (err) {
        console.error(`ModPopupHost: failed to load popup bundle for ${modId}:`, err);
      }
    },
    [bridge]
  );

  useEffect(() => {
    (async () => {
      try {
        const res = await bridge.query(EBridgeQuery.ModUiPopupActive, undefined as any);
        if (res?.popups && Array.isArray(res.popups)) {
          for (const modId of res.popups) {
            loadBundle(modId);
            const stateRes = await bridge.query(EBridgeQuery.ModUiState, { modId });
            if (stateRes?.state) {
              try {
                const parsed = JSON.parse(stateRes.state);
                setStates((prev) => ({ ...prev, [modId]: parsed }));
              } catch (e) {}
            }
          }
        }
      } catch (err) {
        console.error("ModPopupHost: failed to query active popups:", err);
      }
    })();
  }, [bridge, loadBundle]);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.ModUiPopupShow) {
      loadBundle(event.modId);
    } else if (event.type === EBridgeEvent.ModUiPopupHide) {
      setActivePopups((prev) => {
        if (!prev.has(event.modId)) return prev;
        const next = new Map(prev);
        next.delete(event.modId);
        return next;
      });
    } else if (event.type === EBridgeEvent.ModUiState) {
      try {
        const parsed = JSON.parse(event.state);
        setStates((prev) => ({
          ...prev,
          [event.modId]: parsed,
        }));
      } catch (err) {
        console.error(`ModPopupHost: failed to parse state for ${event.modId}:`, err);
      }
    }
  });

  if (activePopups.size === 0) {
    return null;
  }

  return (
    <>
      {Array.from(activePopups.values()).map(({ modId, component: PopupComp }) => {
        const modState = states[modId] ?? {};
        const modEmit = (action: string, data?: any) => emit(modId, action, data);
        return (
          <PopupComp
            key={modId}
            modId={modId}
            state={modState}
            emit={modEmit}
          />
        );
      })}
    </>
  );
}
