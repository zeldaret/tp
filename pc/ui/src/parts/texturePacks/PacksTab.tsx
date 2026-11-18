import { EMenuKey } from "@/types/input";
import type { TRowButton } from "@/types/buttons";
import type { TLegendEntry } from "@/types/input";
import type { TModsPacksTabProps } from "@/types/modsPacks";
import { ETexturePacksZone } from "@/types/texturePacks";
import type { TTexturePacksFocus } from "@/types/texturePacks";
import { useMenuKeys, useTexturePacks, useToast, useUiScale } from "@/hooks";
import { useTexturePackCommands } from "@/hooks/texturePacks/useTexturePackCommands";
import { useTexturePacksFocus } from "@/hooks/texturePacks/useTexturePacksFocus";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { Toast } from "@/components/panels/Toast";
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

function packsLegend(focus: TTexturePacksFocus): readonly TLegendEntry[] {
  if (focus.moving) return pickedLegend;
  if (focus.zone === ETexturePacksZone.List && focus.pack) return listLegend;

  return confirmBackLegend;
}

export function PacksTab({ tab, active, onSelectTab, onSwitchTab, onExit }: TModsPacksTabProps) {
  const ui = useUiScale();
  const layout = texturePacksLayout(ui, modsPacksLayout(ui).body);
  const state = useTexturePacks();
  const [toast, showToast] = useToast();
  const allEnabled = state?.enabled ?? true;
  const commands = useTexturePackCommands(showToast);
  const focus = useTexturePacksFocus(state?.packs ?? null, commands);
  const { packs, zone, index, button, pack, picked } = focus;

  useMenuKeys(active, (key) => {
    if (!picked && key === EMenuKey.Prev) onSwitchTab(-1);
    else if (!picked && key === EMenuKey.Next) onSwitchTab(1);
    else if (key === EMenuKey.Back && !picked && zone === ETexturePacksZone.List) onExit();
    else if (state) focus.handleKey(key);
  });

  return (
    <box style={{ display: active ? undefined : "none" }}>
      <ModsPacksFrame tab={tab} legend={packsLegend(focus)} onSelectTab={onSelectTab}>
        {state && (
          <>
            <PacksSummary box={layout.head} packs={state} />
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
            {!pack && <PacksAbout box={layout.side} />}
            {pack?.preview && <PackPreview box={layout.preview} pack={pack} enabled={pack.enabled && allEnabled} />}
            {pack && (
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
          </>
        )}
        <Toast toast={toast} />
      </ModsPacksFrame>
    </box>
  );
}
