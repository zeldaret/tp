import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import type { TModsPacksTabProps } from "@/types/modsPacks";
import { ETexturePacksZone } from "@/types/texturePacks";
import type { TTexturePacksFocus } from "@/types/texturePacks";
import { useMenuKeys, useTexturePacks, useToast, useUiScale } from "@/hooks";
import { useTexturePackCommands } from "@/hooks/texturePacks/useTexturePackCommands";
import { useTexturePacksFocus } from "@/hooks/texturePacks/useTexturePacksFocus";
import { FrameButton } from "@/components/buttons/FrameButton";
import { Toast } from "@/components/panels/Toast";
import { ModsPacksFrame } from "@/parts/modsPacks/ModsPacksFrame";
import { modsPacksLayout } from "@/parts/modsPacks/modsPacksLayout";
import { confirmBackLegend } from "@/components/buttons/prompts";
import { PackActions } from "./PackActions";
import { PackDetail } from "./PackDetail";
import { PackPreview } from "./PackPreview";
import { PacksAbout } from "./PacksAbout";
import { PacksEmpty } from "./PacksEmpty";
import { PacksList } from "./PacksList";
import { PacksSummary } from "./PacksSummary";
import { texturePacksLayout } from "./texturePacksLayout";
import "./packsTab.css";

const listLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Toggle" },
  { key: EMenuKey.Extra, label: "Move" },
  { key: EMenuKey.Back, label: "Back" },
];

const pickedLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Place" },
  { key: EMenuKey.Back, label: "Cancel" },
];

function packsLegend(focus: TTexturePacksFocus): readonly TLegendEntry[] {
  if (focus.picked) return pickedLegend;
  if (focus.zone === ETexturePacksZone.List && focus.pack) return listLegend;

  return confirmBackLegend;
}

export function PacksTab({ tab, onSelectTab, onSwitchTab, onExit }: TModsPacksTabProps) {
  const ui = useUiScale();
  const layout = texturePacksLayout(ui, modsPacksLayout(ui).body);
  const state = useTexturePacks();
  const [toast, showToast] = useToast();
  const allEnabled = state?.enabled ?? true;
  const commands = useTexturePackCommands(allEnabled, showToast);
  const focus = useTexturePacksFocus(state?.packs ?? null, commands);
  const { packs, zone, index, button, pack, picked } = focus;

  useMenuKeys(true, (key) => {
    if (!picked && key === EMenuKey.Prev) onSwitchTab(-1);
    else if (!picked && key === EMenuKey.Next) onSwitchTab(1);
    else if (key === EMenuKey.Back && !picked && zone === ETexturePacksZone.List) onExit();
    else if (state) focus.handleKey(key);
  });

  return (
    <ModsPacksFrame tab={tab} legend={packsLegend(focus)} onSelectTab={onSelectTab}>
      {state && (
        <>
          <PacksSummary box={layout.head} packs={state} />
          <box className="packsTabFolder" style={{ left: layout.folder.left, top: layout.folder.top }}>
            <FrameButton
              width={layout.folder.width}
              height={layout.folder.height}
              font={layout.buttonFont}
              label="Open Packs Folder"
              selected={zone === ETexturePacksZone.Head}
              onHover={() => focus.focusZone(ETexturePacksZone.Head)}
              onPress={commands.openFolder}
            />
          </box>
          {pack ? (
            <PacksList
              layout={layout}
              packs={packs}
              allEnabled={allEnabled}
              focus={zone === ETexturePacksZone.List || picked ? index : -1}
              pickedId={picked?.id ?? null}
              onFocus={focus.focusRow}
              onToggle={focus.togglePack}
            />
          ) : (
            <PacksEmpty
              layout={layout}
              focus={zone === ETexturePacksZone.List ? button : null}
              onFocus={(next) => focus.focusZone(ETexturePacksZone.List, next)}
              onPress={focus.runAction}
            />
          )}
          {!pack && <PacksAbout box={layout.side} />}
          {pack && <PackPreview box={layout.preview} pack={pack} enabled={pack.enabled && allEnabled} />}
          {pack && <PackDetail box={layout.detail} pack={pack} rank={index + 1} total={packs.length} allEnabled={allEnabled} picked={picked !== null} />}
          {pack && (
            <PackActions
              layout={layout}
              allEnabled={allEnabled}
              moving={picked !== null}
              canMove={focus.canMove}
              focus={zone === ETexturePacksZone.Actions ? button : null}
              onFocus={(next) => focus.focusZone(ETexturePacksZone.Actions, next)}
              onPress={focus.runAction}
            />
          )}
        </>
      )}
      <Toast toast={toast} />
    </ModsPacksFrame>
  );
}
