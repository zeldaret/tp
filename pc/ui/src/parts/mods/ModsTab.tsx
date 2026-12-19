import { useState } from "react";
import type { TRowButton } from "@/types/buttons";
import { EFormFactor } from "@/types/engine";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { EModPopupAction, EModsZone } from "@/types/mods";
import type { TMod, TModsFocus } from "@/types/mods";
import type { TModsPacksTabProps } from "@/types/modsPacks";
import { useMenuKeys, useModList, useToast, useUiScale, useUiSound } from "@/hooks";
import { useModCommands } from "@/hooks/mods/useModCommands";
import { useModsFocus } from "@/hooks/mods/useModsFocus";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { Toast } from "@/components/panels/Toast";
import { DetailsPopup } from "@/parts/modsPacks/DetailsPopup";
import { ModsPacksFrame } from "@/parts/modsPacks/ModsPacksFrame";
import { modsPacksLayout } from "@/parts/modsPacks/modsPacksLayout";
import { InstalledList } from "@/parts/mods/list/InstalledList";
import { ModDetail } from "@/parts/mods/panels/ModDetail";
import { ModsAbout } from "@/parts/mods/panels/ModsAbout";
import { ModsHead } from "@/parts/mods/ModsHead";
import { modsLayout } from "@/parts/mods/modsLayout";
import { confirmBackLegend } from "@/components/buttons/prompts";

const listLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Toggle" },
  { key: EMenuKey.Extra, label: "Load Order" },
  { key: EMenuKey.Back, label: "Back" },
];

const panelLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Toggle" },
  { key: EMenuKey.Extra, label: "Menu (hold: Load Order)" },
  { key: EMenuKey.Back, label: "Back" },
];

const pickedLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Place" },
  { key: EMenuKey.Back, label: "Reset" },
];

const moveButtons: readonly TRowButton[] = [{ label: "Place Here" }, { label: "Reset" }];

function modsLegend(focus: TModsFocus): readonly TLegendEntry[] {
  if (focus.moving) return pickedLegend;
  if (focus.zone === EModsZone.List && focus.mod?.hasPanel) return panelLegend;
  if (focus.zone === EModsZone.List && focus.mod) return listLegend;

  return confirmBackLegend;
}

function popupActions(mod: TMod, canMove: boolean): EModPopupAction[] {
  const actions = [EModPopupAction.Toggle];
  if (canMove) actions.push(EModPopupAction.LoadOrder);
  if (mod.hasPanel) actions.push(EModPopupAction.OpenMenu);

  return actions;
}

function popupLabel(action: EModPopupAction, mod: TMod): string {
  if (action === EModPopupAction.Toggle) return mod.enabled ? "Disable" : "Enable";
  if (action === EModPopupAction.LoadOrder) return "Load Order";

  return "Open Menu";
}

export function ModsTab({ tab, active, onSelectTab, onSwitchTab, onExit }: TModsPacksTabProps) {
  const ui = useUiScale();
  const sound = useUiSound();
  const frame = modsPacksLayout(ui);
  const layout = modsLayout(ui, frame);
  const phone = ui.formFactor === EFormFactor.Phone;
  const source = useModList();
  const [toast, showToast] = useToast();
  const [detailsOpen, setDetailsOpen] = useState(false);
  const commands = useModCommands(showToast);
  const focus = useModsFocus(source, commands);
  const { mods, zone, index, button, mod, picked } = focus;
  const actions = mod ? popupActions(mod, focus.canMove) : [];

  useMenuKeys(active, (key) => {
    if (!picked && key === EMenuKey.Prev) onSwitchTab(-1);
    else if (!picked && key === EMenuKey.Next) onSwitchTab(1);
    else if (key === EMenuKey.Back && !picked && zone === EModsZone.List) onExit();
    else focus.handleKey(key);
  });

  const openDetails = (row: number): void => {
    sound.click();
    focus.focusRow(row);
    setDetailsOpen(true);
  };

  const pressPopup = (action: number): void => {
    const chosen = actions[action];
    if (chosen === EModPopupAction.Toggle) focus.toggle(index);
    else if (chosen === EModPopupAction.LoadOrder) {
      setDetailsOpen(false);
      focus.toggleMove();
    } else if (chosen === EModPopupAction.OpenMenu) {
      setDetailsOpen(false);
      focus.openMenu(index);
    }
  };

  const pressMove = (action: number): void => {
    if (action === 0) focus.toggleMove();
    else focus.cancelMove();
  };

  return (
    <box style={{ display: active ? undefined : "none" }}>
      <ModsPacksFrame tab={tab} legend={modsLegend(focus)} onSelectTab={onSelectTab} onBack={onExit}>
        {phone && focus.moving ? (
          <ButtonRow
            box={layout.headActions}
            buttons={moveButtons}
            buttonWidth={layout.moveButtonWidth}
            height={layout.headActions.height}
            gap={layout.buttonGap}
            font={layout.buttonFont}
            focus={null}
            onFocus={() => undefined}
            onPress={pressMove}
          />
        ) : (
          <ModsHead
            layout={layout}
            mods={mods}
            focus={zone === EModsZone.Head ? button : null}
            onFocus={(next) => focus.focusZone(EModsZone.Head, next)}
            onPress={focus.runHeadAction}
          />
        )}
        {source && (
          <InstalledList
            layout={layout}
            mods={mods}
            focus={zone === EModsZone.List || picked ? index : -1}
            pickedId={picked?.id ?? null}
            moving={focus.moving}
            onHover={focus.focusRow}
            onPress={focus.focusRow}
            onToggle={focus.toggle}
            onOpenMenu={focus.openMenu}
            onDetails={phone ? openDetails : undefined}
            onShift={focus.shift}
            onDragStart={focus.dragStart}
            onDragTo={focus.dragTo}
            onDragEnd={focus.dragEnd}
            onOpenFolder={commands.openFolder}
          />
        )}
        {source && !mod && !phone && <ModsAbout layout={layout} />}
        {mod && !phone && (
          <ModDetail
            layout={layout}
            mod={mod}
            order={index + 1}
            total={mods.length}
            moving={focus.moving}
            canMove={focus.canMove}
            onToggle={() => focus.toggle(index)}
            onToggleMove={focus.toggleMove}
            onCancelMove={focus.cancelMove}
            onOpenMenu={() => focus.openMenu(index)}
          />
        )}
        {phone && detailsOpen && mod && !picked && (
          <DetailsPopup
            layout={frame.popup}
            buttons={actions.map((action) => ({ label: popupLabel(action, mod) }))}
            onPress={pressPopup}
            onClose={() => setDetailsOpen(false)}
          >
            <ModDetail
              layout={{ ...layout, detail: frame.popup.body }}
              mod={mod}
              order={index + 1}
              total={mods.length}
              moving={false}
              canMove={focus.canMove}
              showHints={false}
              onToggle={() => focus.toggle(index)}
              onToggleMove={focus.toggleMove}
              onCancelMove={focus.cancelMove}
              onOpenMenu={() => focus.openMenu(index)}
            />
          </DetailsPopup>
        )}
        <Toast toast={toast} />
      </ModsPacksFrame>
    </box>
  );
}
