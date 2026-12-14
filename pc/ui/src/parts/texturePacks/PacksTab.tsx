import { useState } from "react";
import { EMenuKey } from "@/types/input";
import type { TRowButton } from "@/types/buttons";
import { EFormFactor } from "@/types/engine";
import type { TLegendEntry } from "@/types/input";
import type { TModsPacksTabProps } from "@/types/modsPacks";
import { EPackPopupAction, ETexturePacksZone } from "@/types/texturePacks";
import type { TTexturePack, TTexturePacksFocus } from "@/types/texturePacks";
import { useMenuKeys, useTexturePacks, useToast, useUiScale, useUiSound } from "@/hooks";
import { useTexturePackCommands } from "@/hooks/texturePacks/useTexturePackCommands";
import { useTexturePacksFocus } from "@/hooks/texturePacks/useTexturePacksFocus";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { Toast } from "@/components/panels/Toast";
import { DetailsPopup } from "@/parts/modsPacks/DetailsPopup";
import { ModsPacksFrame } from "@/parts/modsPacks/ModsPacksFrame";
import { modsPacksLayout } from "@/parts/modsPacks/modsPacksLayout";
import { confirmBackLegend } from "@/components/buttons/prompts";
import { PackDetail } from "./PackDetail";
import { PackPreview } from "./PackPreview";
import { PacksAbout } from "./PacksAbout";
import { PacksEmpty } from "./PacksEmpty";
import { PacksList } from "./PacksList";
import { PacksSummary } from "./PacksSummary";
import { texturePacksLayout } from "./texturePacksLayout";

const listLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Toggle" },
  { key: EMenuKey.Extra, label: "Load Order" },
  { key: EMenuKey.Back, label: "Back" },
];

const pickedLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Place" },
  { key: EMenuKey.Back, label: "Reset" },
];

const headButtons: readonly TRowButton[] = [{ label: "Reload Packs" }, { label: "Open Packs Folder" }];
const moveButtons: readonly TRowButton[] = [{ label: "Place Here" }, { label: "Reset" }];

function packsLegend(focus: TTexturePacksFocus): readonly TLegendEntry[] {
  if (focus.moving) return pickedLegend;
  if (focus.zone === ETexturePacksZone.List && focus.pack) return listLegend;

  return confirmBackLegend;
}

function popupActions(canMove: boolean): EPackPopupAction[] {
  return canMove ? [EPackPopupAction.Toggle, EPackPopupAction.LoadOrder] : [EPackPopupAction.Toggle];
}

function popupLabel(action: EPackPopupAction, pack: TTexturePack): string {
  if (action === EPackPopupAction.LoadOrder) return "Load Order";

  return pack.enabled ? "Turn Off" : "Turn On";
}

export function PacksTab({ tab, active, onSelectTab, onSwitchTab, onExit }: TModsPacksTabProps) {
  const ui = useUiScale();
  const sound = useUiSound();
  const frame = modsPacksLayout(ui);
  const layout = texturePacksLayout(ui, frame);
  const phone = ui.formFactor === EFormFactor.Phone;
  const state = useTexturePacks();
  const [toast, showToast] = useToast();
  const [detailsOpen, setDetailsOpen] = useState(false);
  const allEnabled = state?.enabled ?? true;
  const commands = useTexturePackCommands(showToast);
  const focus = useTexturePacksFocus(state?.packs ?? null, commands);
  const { packs, zone, index, button, pack, picked } = focus;
  const actions = popupActions(focus.canMove);

  useMenuKeys(active, (key) => {
    if (!picked && key === EMenuKey.Prev) onSwitchTab(-1);
    else if (!picked && key === EMenuKey.Next) onSwitchTab(1);
    else if (key === EMenuKey.Back && !picked && zone === ETexturePacksZone.List) onExit();
    else if (state) focus.handleKey(key);
  });

  const openDetails = (row: number): void => {
    sound.click();
    focus.focusRow(row);
    setDetailsOpen(true);
  };

  const pressPopup = (action: number): void => {
    const chosen = actions[action];
    if (chosen === EPackPopupAction.Toggle) focus.togglePack(index);
    else if (chosen === EPackPopupAction.LoadOrder) {
      setDetailsOpen(false);
      focus.toggleMove();
    }
  };

  const pressMove = (action: number): void => {
    if (action === 0) focus.toggleMove();
    else focus.cancelMove();
  };

  return (
    <box style={{ display: active ? undefined : "none" }}>
      <ModsPacksFrame tab={tab} legend={packsLegend(focus)} onSelectTab={onSelectTab} onBack={onExit}>
        {state && (
          <>
            {layout.showSummary && <PacksSummary box={layout.head} packs={state} />}
            {phone && focus.moving ? (
              <ButtonRow
                box={layout.headActions}
                buttons={moveButtons}
                buttonWidth={layout.headButtonWidth}
                height={layout.headActions.height}
                gap={layout.buttonGap}
                font={layout.buttonFont}
                focus={null}
                onFocus={() => undefined}
                onPress={pressMove}
              />
            ) : (
              <ButtonRow
                box={layout.headActions}
                buttons={headButtons}
                buttonWidth={layout.headButtonWidth}
                height={layout.headActions.height}
                gap={layout.buttonGap}
                font={layout.buttonFont}
                focus={zone === ETexturePacksZone.Head ? button : null}
                onFocus={(next) => focus.focusZone(ETexturePacksZone.Head, next)}
                onPress={focus.runHeadAction}
              />
            )}
            {pack ? (
              <PacksList
                layout={layout}
                packs={packs}
                allEnabled={allEnabled}
                focus={zone === ETexturePacksZone.List || picked ? index : -1}
                pickedId={picked?.id ?? null}
                moving={focus.moving}
                onFocus={focus.focusRow}
                onToggle={focus.togglePack}
                onDetails={phone ? openDetails : undefined}
                onShift={focus.shift}
                onDragStart={focus.dragStart}
                onDragTo={focus.dragTo}
                onDragEnd={focus.dragEnd}
              />
            ) : (
              <PacksEmpty
                layout={layout}
                focus={zone === ETexturePacksZone.List ? button : null}
                onFocus={(next) => focus.focusZone(ETexturePacksZone.List, next)}
                onPress={focus.runEmptyAction}
              />
            )}
            {!pack && !phone && <PacksAbout box={layout.side} />}
            {pack?.preview && !phone && <PackPreview box={layout.preview} pack={pack} enabled={pack.enabled && allEnabled} />}
            {pack && !phone && (
              <PackDetail
                box={pack.preview ? layout.detailBelowPreview : layout.side}
                pack={pack}
                rank={index + 1}
                total={packs.length}
                allEnabled={allEnabled}
                moving={focus.moving}
                canMove={focus.canMove}
                onToggle={() => focus.togglePack(index)}
                onToggleMove={focus.toggleMove}
                onCancelMove={focus.cancelMove}
              />
            )}
            {phone && detailsOpen && pack && !picked && (
              <DetailsPopup
                layout={frame.popup}
                buttons={actions.map((action) => ({ label: popupLabel(action, pack) }))}
                onPress={pressPopup}
                onClose={() => setDetailsOpen(false)}
              >
                {pack.preview && <PackPreview box={layout.popupPreview} pack={pack} enabled={pack.enabled && allEnabled} />}
                <PackDetail
                  box={pack.preview ? layout.popupDetail : frame.popup.body}
                  pack={pack}
                  rank={index + 1}
                  total={packs.length}
                  allEnabled={allEnabled}
                  moving={false}
                  canMove={focus.canMove}
                  showHints={false}
                  onToggle={() => focus.togglePack(index)}
                  onToggleMove={focus.toggleMove}
                  onCancelMove={focus.cancelMove}
                />
              </DetailsPopup>
            )}
          </>
        )}
        <Toast toast={toast} />
      </ModsPacksFrame>
    </box>
  );
}
