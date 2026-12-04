import { EBridgeQuery } from "@/types/bridge";
import type { TBridge } from "@/types/bridge";
import { EModUiKind } from "@/types/modUi";
import type { TLoadedModUi } from "@/types/modUi";
import { evalModBundle } from "./evalModBundle";
import { parseModState } from "./parseModState";

const bundleQueries = {
  [EModUiKind.Panel]: EBridgeQuery.ModUiPanelBundle,
  [EModUiKind.Popup]: EBridgeQuery.ModUiPopupBundle,
} as const;

export async function loadModUi(bridge: TBridge, modId: string, kind: EModUiKind): Promise<TLoadedModUi | null> {
  const bundle = await bridge.query(bundleQueries[kind], { modId });
  if (!bundle.ok || !bundle.bundle) return null;

  const entry = evalModBundle(bundle.bundle, modId, kind);
  if (!entry) return null;

  const stateReply = await bridge.query(EBridgeQuery.ModUiState, { modId });
  return { entry, state: parseModState(stateReply.state) };
}
