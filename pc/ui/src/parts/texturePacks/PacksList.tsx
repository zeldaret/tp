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
  moving: boolean;
  onFocus: (index: number) => void;
  onToggle: (index: number) => void;
  onDetails?: (index: number) => void;
  onShift: (delta: number) => void;
  onDragStart: (index: number) => void;
  onDragTo: (index: number) => void;
  onDragEnd: () => void;
}

export function PacksList({
  layout,
  packs,
  allEnabled,
  focus,
  pickedId,
  moving,
  onFocus,
  onToggle,
  onDetails,
  onShift,
  onDragStart,
  onDragTo,
  onDragEnd,
}: IPacksListProps) {
  return (
    <Panel box={layout.list}>
      <List box={layout.listBody} gap={layout.rowGap}>
        {(rowWidth, view) =>
          packs.map((pack, index) => (
            <PackRow
              key={pack.id}
              pack={pack}
              index={index}
              width={rowWidth}
              height={layout.rowHeight}
              pitch={layout.rowHeight + layout.rowGap}
              font={layout.rowFont}
              toggleWidth={layout.toggleWidth}
              toggleHeight={layout.toggleHeight}
              detailsWidth={layout.detailsWidth}
              clipText={layout.clipRowText}
              allEnabled={allEnabled}
              selected={focus === index}
              picked={pickedId === pack.id}
              moving={moving && pickedId === pack.id}
              dim={moving && pickedId !== pack.id}
              canUp={index > 0}
              canDown={index < packs.length - 1}
              view={view}
              onHover={() => onFocus(index)}
              onPress={() => onFocus(index)}
              onToggle={() => onToggle(index)}
              onDetails={onDetails ? () => onDetails(index) : undefined}
              onShift={onShift}
              onDragStart={() => onDragStart(index)}
              onDragTo={onDragTo}
              onDragEnd={onDragEnd}
            />
          ))
        }
      </List>
    </Panel>
  );
}
