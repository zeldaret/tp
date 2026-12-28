import { useState } from "react";
import { EDispatchType } from "@/types/bridge";
import { EFormFactor } from "@/types/engine";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { EPauseItem, EPauseZone } from "@/types/pause";
import { ERoute } from "@/types/router";
import type { TPauseEntry, TPauseFocus } from "@/types/pause";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useMenuKeys, useToast, useUiScale, useUiSound } from "@/hooks";
import { usePauseMoreItems } from "@/hooks/pause/usePauseMoreItems";
import { usePlayTime } from "@/hooks/pause/usePlayTime";
import { OverlayLayout } from "@/layouts/overlay/OverlayLayout";
import { useRouter } from "@/router/routerContext";
import { PageFrame } from "@/components/page/PageFrame";
import { Dialog } from "@/components/panels/Dialog";
import { Toast } from "@/components/panels/Toast";
import { PauseMorePanel } from "@/parts/pause/PauseMorePanel";
import { PauseMapLoaderPanel } from "@/parts/pause/PauseMapLoaderPanel";
import { PauseSlab } from "@/parts/pause/PauseSlab";
import { pauseBottomItems, pauseMainItems, pauseMapLoaderIndex, pauseMoreIndex } from "@/parts/pause/pauseItems";
import { pauseLayout } from "@/parts/pause/pauseLayout";
import { focusedPauseEntry } from "@/utils/pause/focusedPauseEntry";
import { movePauseFocus } from "@/utils/pause/movePauseFocus";
import { movePhonePauseFocus } from "@/utils/pause/movePhonePauseFocus";
import { pauseReturnFocus } from "@/utils/pause/pauseReturnFocus";
import { playTimeLabel } from "@/utils/pause/playTimeLabel";
import "./pause.css";

const firstSlabDelayMS = 40;
const staggerMS = 50;

const pauseLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Select" },
  { key: EMenuKey.Back, label: "Resume" },
];

const moreLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Select" },
  { key: EMenuKey.Back, label: "Close" },
];

export function Pause() {
  const bridge = useAppBridge();
  const router = useRouter();
  const sound = useUiSound();
  const playTime = usePlayTime();
  const moreItems = usePauseMoreItems();
  const ui = useUiScale();
  const layout = pauseLayout(ui, pauseMainItems.length, moreItems.length);

  const [focus, setFocus] = useState<TPauseFocus>(() => pauseReturnFocus(router.from));
  const [moreOpen, setMoreOpen] = useState(focus.zone === EPauseZone.More);
  const [mapLoaderOpen, setMapLoaderOpen] = useState(false);
  const [confirming, setConfirming] = useState<TPauseEntry | null>(null);
  const [toast, showToast] = useToast();

  const isFocused = (zone: EPauseZone, index: number): boolean => focus.zone === zone && focus.index === index;

  const focusOn = (next: TPauseFocus): void => {
    if (isFocused(next.zone, next.index)) return;

    sound.hover();
    setFocus(next);
  };

  const hover = (next: TPauseFocus): void => {
    if (mapLoaderOpen) return;
    if (moreOpen && next.zone !== EPauseZone.More) return;

    focusOn(next);
  };

  const resume = (): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.GameResume });
  };

  const openMapLoader = (): void => {
    sound.click();
    setMoreOpen(false);
    setMapLoaderOpen(true);
  };

  const closeMapLoader = (): void => {
    sound.click();
    setMapLoaderOpen(false);
    setMoreOpen(true);
    setFocus({ zone: EPauseZone.More, index: pauseMapLoaderIndex });
  };

  const openMore = (): void => {
    sound.hover();
    setMoreOpen(true);
    setFocus({ zone: EPauseZone.More, index: 0 });
  };

  const closeMore = (): void => {
    sound.click();
    setMoreOpen(false);
    setFocus({ zone: EPauseZone.Main, index: pauseMoreIndex });
  };

  const notReady = (entry: TPauseEntry): void => {
    sound.click();
    showToast(`${entry.label} is not available yet`);
  };

  const activate = (entry: TPauseEntry | undefined): void => {
    if (!entry) return;

    if (entry.confirm) {
      sound.click();
      setConfirming(entry);
      return;
    }

    switch (entry.key) {
      case EPauseItem.Resume:
        resume();
        return;
      case EPauseItem.MapLoader:
        openMapLoader();
        return;
      case EPauseItem.More:
        openMore();
        return;
      case EPauseItem.Mods:
        sound.click();
        router.replace(ERoute.Mods);
        return;
      case EPauseItem.Settings:
        sound.click();
        router.replace(ERoute.PauseSettings);
        return;
      case EPauseItem.Freecam:
        sound.click();
        bridge.dispatch({ type: EDispatchType.FreecamToggle });
        bridge.dispatch({ type: EDispatchType.GameResume });
        return;
      case EPauseItem.Screenshots:
        sound.click();
        router.replace(ERoute.PauseScreenshots);
        return;
      case EPauseItem.Updates:
        sound.click();
        router.replace(ERoute.Updates);
        return;
      case EPauseItem.BugReport:
        sound.click();
        router.replace(ERoute.BugReport);
        return;
      default:
        notReady(entry);
    }
  };

  const runConfirm = (): void => {
    const entry = confirming;
    setConfirming(null);

    if (entry?.key === EPauseItem.Escape) bridge.dispatch({ type: EDispatchType.GameRespawn });
    else if (entry?.key === EPauseItem.Title) bridge.dispatch({ type: EDispatchType.GameTitle });
    else if (entry?.key === EPauseItem.Exit) bridge.dispatch({ type: EDispatchType.GameExit });
  };

  const press = (entry: TPauseEntry): void => {
    if (!moreOpen && !mapLoaderOpen) activate(entry);
  };

  const clickAway = (): void => {
    if (mapLoaderOpen) closeMapLoader();
    else if (moreOpen) closeMore();
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back) {
      if (moreOpen) closeMore();
      else resume();
      return;
    }

    if (key === EMenuKey.Confirm) {
      activate(focusedPauseEntry(focus, moreItems));
      return;
    }

    if (moreOpen && key === EMenuKey.Left) {
      closeMore();
      return;
    }

    if (!moreOpen && key === EMenuKey.Right && isFocused(EPauseZone.Main, pauseMoreIndex)) {
      openMore();
      return;
    }

    focusOn(ui.formFactor === EFormFactor.Phone ? movePhonePauseFocus(focus, key, moreItems.length) : movePauseFocus(focus, key, moreItems.length));
  });

  return (
    <OverlayLayout>
      <PageFrame title="Paused" hint={playTime ? playTimeLabel(playTime) : undefined} legend={moreOpen || mapLoaderOpen ? moreLegend : pauseLegend}>
        <box className="pause" onClick={clickAway}>
          <box className={moreOpen || mapLoaderOpen ? "pauseColumn pauseColumnDim" : "pauseColumn"}>
            {pauseMainItems.map((entry, index) => {
              const box = layout.slabs[index];
              if (!box) return null;

              return (
                <PauseSlab
                  key={entry.key}
                  entry={entry}
                  box={box}
                  font={layout.slabFont}
                  selected={isFocused(EPauseZone.Main, index)}
                  delay={firstSlabDelayMS + index * staggerMS}
                  onHover={() => hover({ zone: EPauseZone.Main, index })}
                  onPress={() => press(entry)}
                />
              );
            })}
            {pauseBottomItems.map((entry, index) => {
              const box = layout.bottom[index];
              if (!box) return null;

              return (
                <PauseSlab
                  key={entry.key}
                  entry={entry}
                  box={box}
                  font={layout.bottomFont}
                  selected={isFocused(EPauseZone.Bottom, index)}
                  delay={firstSlabDelayMS + (pauseMainItems.length + index) * staggerMS}
                  frameScale={layout.bottomFrameScale}
                  onHover={() => hover({ zone: EPauseZone.Bottom, index })}
                  onPress={() => press(entry)}
                />
              );
            })}
          </box>
          {moreOpen && (
            <PauseMorePanel
              layout={layout}
              items={moreItems}
              focus={focus.zone === EPauseZone.More ? focus.index : null}
              onHover={(index) => hover({ zone: EPauseZone.More, index })}
              onPress={(index) => activate(moreItems[index])}
            />
          )}
          {mapLoaderOpen && (
            <PauseMapLoaderPanel box={layout.mapLoader} onClose={closeMapLoader} />
          )}
        </box>
        <Toast toast={toast} />
      </PageFrame>
      {confirming?.confirm && (
        <Dialog
          title={confirming.confirm.title}
          body={confirming.confirm.body}
          confirmLabel={confirming.confirm.confirmLabel}
          danger={confirming.confirm.danger}
          onConfirm={runConfirm}
          onCancel={() => setConfirming(null)}
        />
      )}
    </OverlayLayout>
  );
}
