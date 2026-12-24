import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { EInstallPhase, ELoad } from "@/types/modBrowser";
import type { TModBrowserState } from "@/types/modBrowser";
import { useAppBridge } from "@/bridge/useAppBridge";

const missingBrowser: TModBrowserState = {
  online: false,
  gameVersion: "",
  siteUrl: "",
  listing: { load: ELoad.Failed, error: "The mod browser is not part of this build.", query: { text: "", category: "", labels: [], official: false, sort: "", page: 1, perPage: 12 }, mods: [], page: 1, totalPages: 1, total: 0 },
  categories: [],
  labels: [],
  detail: { load: ELoad.Idle, error: "", slug: "", mod: null },
  install: { phase: EInstallPhase.Idle, target: "", name: "", received: 0, total: 0, error: "" },
  installs: [],
  link: null,
};

export function useModBrowserState(): TModBrowserState | null {
  const bridge = useAppBridge();
  const query = useBridgeQuery(bridge, EBridgeQuery.ModBrowserState);
  const [pushed, setPushed] = useState<TModBrowserState | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type !== EBridgeEvent.ModBrowserChanged) return;

    const { type, ...state } = event;
    setPushed(state);
  });

  if (pushed) return pushed;
  if (query.status === "error") return missingBrowser;

  return query.data;
}
