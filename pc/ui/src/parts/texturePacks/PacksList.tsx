import type { TTexturePack, TTexturePacksLayout } from "@/types/texturePacks";
import { List } from "@/components/lists/List";
import { Panel } from "@/components/panels/Panel";
import { PackRow } from "./PackRow";

export interface IPacksListProps {
  layout: TTexturePacksLayout;
  packs: readonly TTexturePack[];
  allEnabled: boolean;
  focus: number;
  pickedId: string | null;
  onFocus: (index: number) => void;
  onToggle: (index: number) => void;
}

export function PacksList({ layout, packs, allEnabled, focus, pickedId, onFocus, onToggle }: IPacksListProps) {
  return (
    <Panel box={layout.list}>
      <List box={layout.listBody} gap={layout.rowGap}>
        {(rowWidth, view) =>
          packs.map((pack, index) => (
            <PackRow
              key={pack.id}
              pack={pack}
              rank={index + 1}
              width={rowWidth}
              height={layout.rowHeight}
              font={layout.rowFont}
              allEnabled={allEnabled}
              selected={focus === index}
              picked={pickedId === pack.id}
              view={view}
              onHover={() => onFocus(index)}
              onPress={() => onFocus(index)}
              onToggle={() => onToggle(index)}
            />
          ))
        }
      </List>
    </Panel>
  );
}
