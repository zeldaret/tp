import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { EModsZone } from "@/types/mods";
import type { TModsFocus } from "@/types/mods";
import type { TModsPacksTabProps } from "@/types/modsPacks";
import { useMenuKeys, useModList, useToast, useUiScale } from "@/hooks";
import { useModCommands } from "@/hooks/mods/useModCommands";
import { useModsFocus } from "@/hooks/mods/useModsFocus";
import { Toast } from "@/components/panels/Toast";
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
  { key: EMenuKey.Extra, label: "Menu" },
  { key: EMenuKey.Back, label: "Back" },
];

const pickedLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Place" },
  { key: EMenuKey.Back, label: "Reset" },
];

function modsLegend(focus: TModsFocus): readonly TLegendEntry[] {
  if (focus.moving) return pickedLegend;
  if (focus.zone === EModsZone.List && focus.mod?.hasPanel) return panelLegend;
  if (focus.zone === EModsZone.List && focus.mod) return listLegend;

  return confirmBackLegend;
}

export function ModsTab({ tab, active, onSelectTab, onSwitchTab, onExit }: TModsPacksTabProps) {
  const ui = useUiScale();
  const layout = modsLayout(ui, modsPacksLayout(ui).body);
  const source = useModList();
  const [toast, showToast] = useToast();
  const commands = useModCommands(showToast);
  const focus = useModsFocus(source, commands);
  const { mods, zone, index, button, mod, picked } = focus;

  useMenuKeys(active, (key) => {
    if (!picked && key === EMenuKey.Prev) onSwitchTab(-1);
    else if (!picked && key === EMenuKey.Next) onSwitchTab(1);
    else if (key === EMenuKey.Back && !picked && zone === EModsZone.List) onExit();
    else focus.handleKey(key);
  });

  return (
    <box style={{ display: active ? undefined : "none" }}>
      <ModsPacksFrame tab={tab} legend={modsLegend(focus)} onSelectTab={onSelectTab}>
        <ModsHead
          layout={layout}
          mods={mods}
          focus={zone === EModsZone.Head ? button : null}
          onFocus={(next) => focus.focusZone(EModsZone.Head, next)}
          onPress={focus.runHeadAction}
        />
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
            onShift={focus.shift}
            onDragStart={focus.dragStart}
            onDragTo={focus.dragTo}
            onDragEnd={focus.dragEnd}
            onOpenFolder={commands.openFolder}
          />
        )}
        {source && !mod && <ModsAbout layout={layout} />}
        {mod && (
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
        <Toast toast={toast} />
      </ModsPacksFrame>
    </box>
  );
}
