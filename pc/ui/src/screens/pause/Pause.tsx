import { useState } from "react";
import { EDispatchType, ESystemTarget } from "@/types/bridge";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { EPauseItem, EPauseZone } from "@/types/pause";
import { ERoute } from "@/types/router";
import type { TPauseEntry, TPauseFocus } from "@/types/pause";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useMenuKeys, useToast, useUiScale, useUiSound } from "@/hooks";
import { usePlayTime } from "@/hooks/pause/usePlayTime";
import { OverlayLayout } from "@/layouts/overlay/OverlayLayout";
import { useRouter } from "@/router/routerContext";
import { PageFrame } from "@/components/page/PageFrame";
import { Dialog } from "@/components/panels/Dialog";
import { Toast } from "@/components/panels/Toast";
import { PauseMorePanel } from "@/parts/pause/PauseMorePanel";
import { PauseSlab } from "@/parts/pause/PauseSlab";
import { pauseBottomItems, pauseMainItems, pauseMoreIndex, pauseMoreItems, pauseSettingsIndex } from "@/parts/pause/pauseItems";
import { pauseLayout } from "@/parts/pause/pauseLayout";
import { focusedPauseEntry } from "@/utils/pause/focusedPauseEntry";
import { movePauseFocus } from "@/utils/pause/movePauseFocus";
import { playTimeLabel } from "@/utils/pause/playTimeLabel";
import "./pause.css";

const firstSlabDelayMS = 40;
const staggerMS = 50;
const bottomFrameScale = 0.7;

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
  const layout = pauseLayout(useUiScale(), pauseMainItems.length, pauseMoreItems.length);

  const [focus, setFocus] = useState<TPauseFocus>({ zone: EPauseZone.Main, index: router.from === ERoute.PauseSettings ? pauseSettingsIndex : 0 });
  const [moreOpen, setMoreOpen] = useState(false);
  const [confirming, setConfirming] = useState<TPauseEntry | null>(null);
  const [toast, showToast] = useToast();

  const isFocused = (zone: EPauseZone, index: number): boolean => focus.zone === zone && focus.index === index;

  const focusOn = (next: TPauseFocus): void => {
    if (isFocused(next.zone, next.index)) return;

    sound.hover();
    setFocus(next);
  };

  const hover = (next: TPauseFocus): void => {
    if (moreOpen && next.zone !== EPauseZone.More) return;

    focusOn(next);
  };

  const resume = (): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.GameResume });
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

  const openFolder = (target: ESystemTarget, name: string): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.SystemOpen, target });
    showToast(`Opened the ${name} folder`);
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
      case EPauseItem.More:
        openMore();
        return;
      case EPauseItem.Mods:
        openFolder(ESystemTarget.Mods, "mods");
        return;
      case EPauseItem.TexturePacks:
        openFolder(ESystemTarget.TexturePacks, "texture packs");
        return;
      case EPauseItem.Settings:
        sound.click();
        router.replace(ERoute.PauseSettings);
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

  const pressMain = (entry: TPauseEntry): void => {
    if (moreOpen) closeMore();
    else activate(entry);
  };

  const pressBottom = (entry: TPauseEntry): void => {
    if (!moreOpen) activate(entry);
  };

  const clickAway = (): void => {
    if (moreOpen) closeMore();
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back) {
      if (moreOpen) closeMore();
      else resume();
      return;
    }

    if (key === EMenuKey.Confirm) {
      activate(focusedPauseEntry(focus));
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

    focusOn(movePauseFocus(focus, key));
  });


  return (
    <OverlayLayout>
      <PageFrame title="Paused" hint={playTime ? playTimeLabel(playTime) : undefined} legend={moreOpen ? moreLegend : pauseLegend}>
        <box className="pause" onClick={clickAway}>
          <box className={moreOpen ? "pauseColumn pauseColumnDim" : "pauseColumn"}>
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
                  onPress={() => pressMain(entry)}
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
                  frameScale={bottomFrameScale}
                  onHover={() => hover({ zone: EPauseZone.Bottom, index })}
                  onPress={() => pressBottom(entry)}
                />
              );
            })}
          </box>
          {moreOpen && (
            <PauseMorePanel
              layout={layout}
              focus={focus.zone === EPauseZone.More ? focus.index : null}
              onHover={(index) => hover({ zone: EPauseZone.More, index })}
              onPress={(index) => activate(pauseMoreItems[index])}
            />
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
