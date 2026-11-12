import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { EModsZone } from "@/types/mods";
import type { TModsFocus } from "@/types/mods";
import type { TModsPacksTabProps } from "@/types/modsPacks";
import { useMenuKeys, useModList, useToast, useUiScale } from "@/hooks";
import { useModCommands } from "@/hooks/mods/useModCommands";
import { useModsFocus } from "@/hooks/mods/useModsFocus";
import { ButtonRow } from "@/components/buttons/ButtonRow";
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
  { key: EMenuKey.Extra, label: "Move" },
  { key: EMenuKey.Back, label: "Back" },
];

const pickedLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Place" },
  { key: EMenuKey.Back, label: "Cancel" },
];

function modsLegend(focus: TModsFocus): readonly TLegendEntry[] {
  if (focus.picked) return pickedLegend;
  if (focus.zone === EModsZone.List && focus.mod) return listLegend;

  return confirmBackLegend;
}

export function ModsTab({ tab, onSelectTab, onSwitchTab, onExit }: TModsPacksTabProps) {
  const ui = useUiScale();
  const layout = modsLayout(ui, modsPacksLayout(ui).body);
  const source = useModList();
  const [toast, showToast] = useToast();
  const commands = useModCommands(showToast);
  const focus = useModsFocus(source, commands);
  const { mods, zone, index, mod, picked } = focus;

  useMenuKeys(true, (key) => {
    if (!picked && key === EMenuKey.Prev) onSwitchTab(-1);
    else if (!picked && key === EMenuKey.Next) onSwitchTab(1);
    else if (key === EMenuKey.Back && !picked && zone === EModsZone.List) onExit();
    else focus.handleKey(key);
  });

  return (
    <ModsPacksFrame tab={tab} legend={modsLegend(focus)} onSelectTab={onSelectTab}>
      <ModsHead
        layout={layout}
        mods={mods}
        focused={zone === EModsZone.Head}
        onHover={() => focus.focusZone(EModsZone.Head)}
        onOpenFolder={commands.openFolder}
      />
      {source && (
        <InstalledList
          layout={layout}
          mods={mods}
          focus={zone === EModsZone.List || picked ? index : -1}
          pickedId={picked?.id ?? null}
          onHover={focus.focusRow}
          onPress={focus.focusRow}
          onToggle={focus.toggle}
          onMove={focus.nudge}
          onOpenFolder={commands.openFolder}
        />
      )}
      {source && !mod && <ModsAbout layout={layout} />}
      {mod && <ModDetail layout={layout} mod={mod} order={index + 1} total={mods.length} picked={picked !== null} />}
      {mod && (
        <ButtonRow
          box={layout.actions}
          buttons={[{ label: picked ? "Place Here" : "Change Load Order", disabled: !focus.canMove }]}
          buttonWidth={layout.actions.width}
          height={layout.actions.height}
          gap={0}
          font={layout.buttonFont}
          focus={zone === EModsZone.Actions ? 0 : null}
          onFocus={() => focus.focusZone(EModsZone.Actions)}
          onPress={focus.pressAction}
        />
      )}
      <Toast toast={toast} />
    </ModsPacksFrame>
  );
}
