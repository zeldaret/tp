import { EMenuKey } from "@/types/input";
import { EModKind } from "@/types/mods";
import type { TMod, TModsLayout } from "@/types/mods";
import { EParchmentTone } from "@/types/panels";
import { useUiScale } from "@/hooks";
import { Parchment } from "@/components/panels/Parchment";

const kindNames: Readonly<Record<EModKind, string>> = {
  [EModKind.Code]: "Code mod",
  [EModKind.Asset]: "Asset mod",
  [EModKind.Mixed]: "Code and assets",
};

export interface IModDetailProps {
  layout: TModsLayout;
  mod: TMod;
  order: number;
  total: number;
  moving: boolean;
  canMove: boolean;
  showHints?: boolean;
  onToggle: () => void;
  onToggleMove: () => void;
  onCancelMove: () => void;
  onOpenMenu: () => void;
}

export function ModDetail({ layout, mod, order, total, moving, canMove, showHints = true, onToggle, onToggleMove, onCancelMove, onOpenMenu }: IModDetailProps) {
  const { px } = useUiScale();
  const hints = showHints && layout.detail.height >= px(480);
  const showFolder = layout.detail.height >= px(520);
  const hasPanel = mod.hasPanel;

  return (
    <Parchment box={layout.detail} title={mod.name} fadeKey={mod.id}>
      <Parchment.Row label="AUTHOR">{mod.author}</Parchment.Row>
      <Parchment.Row label="VERSION" tone={EParchmentTone.Mono}>
        {mod.version}
      </Parchment.Row>
      <Parchment.Row label="TYPE">{kindNames[mod.kind] ?? kindNames[EModKind.Code]}</Parchment.Row>
      <Parchment.Row label="LOAD ORDER">{`${order} of ${total}`}</Parchment.Row>
      <Parchment.Row label="STATUS" tone={mod.enabled ? EParchmentTone.Good : EParchmentTone.Plain}>
        {mod.enabled ? "Enabled" : "Disabled"}
      </Parchment.Row>
      <Parchment.Divider />
      <Parchment.Text>{mod.description}</Parchment.Text>
      {mod.error && <Parchment.Text tone={EParchmentTone.Note}>{mod.error}</Parchment.Text>}
      {mod.needsRestart && <Parchment.Text tone={EParchmentTone.Note}>Takes effect after restarting the game</Parchment.Text>}
      {moving && <Parchment.Text tone={EParchmentTone.Note}>Moving. Mods lower in the list load later and win over earlier ones.</Parchment.Text>}
      <Parchment.Footer>
        {showFolder && (
          <Parchment.Row label="FOLDER" tone={EParchmentTone.Mono}>
            {mod.rootPath}
          </Parchment.Row>
        )}
        {hints && !moving && <Parchment.Hint action={EMenuKey.Confirm} label={mod.enabled ? "DISABLE MOD" : "ENABLE MOD"} onPress={onToggle} />}
        {hints && !moving && hasPanel && <Parchment.Hint action={EMenuKey.Extra} label="OPEN MENU, HOLD FOR LOAD ORDER" onPress={onOpenMenu} />}
        {hints && !moving && canMove && !hasPanel && <Parchment.Hint action={EMenuKey.Extra} label="CHANGE LOAD ORDER" onPress={onToggleMove} />}
        {hints && moving && <Parchment.Hint action={EMenuKey.Confirm} label="PLACE HERE" onPress={onToggleMove} />}
        {hints && moving && <Parchment.Hint action={EMenuKey.Back} label="RESET" onPress={onCancelMove} />}
      </Parchment.Footer>
    </Parchment>
  );
}
