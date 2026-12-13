import type { TMod, TModsLayout } from "@/types/mods";
import { useUiScale } from "@/hooks";
import { FrameButton } from "@/components/buttons/FrameButton";
import { List } from "@/components/lists/List";
import { EmptyState } from "@/components/panels/EmptyState";
import { Panel } from "@/components/panels/Panel";
import { ModRow } from "./ModRow";
import "./installedList.css";

export interface IInstalledListProps {
  layout: TModsLayout;
  mods: readonly TMod[];
  focus: number;
  pickedId: string | null;
  moving: boolean;
  onHover: (index: number) => void;
  onPress: (index: number) => void;
  onToggle: (index: number) => void;
  onOpenMenu: (index: number) => void;
  onDetails?: (index: number) => void;
  onShift: (delta: number) => void;
  onDragStart: (index: number) => void;
  onDragTo: (index: number) => void;
  onDragEnd: () => void;
  onOpenFolder: () => void;
}

export function InstalledList({
  layout,
  mods,
  focus,
  pickedId,
  moving,
  onHover,
  onPress,
  onToggle,
  onOpenMenu,
  onDetails,
  onShift,
  onDragStart,
  onDragTo,
  onDragEnd,
  onOpenFolder,
}: IInstalledListProps) {
  const { px } = useUiScale();

  if (mods.length === 0) {
    return (
      <Panel box={layout.list}>
        <EmptyState box={layout.listBody} title="No Mods Installed" body="Drop mods into the mods folder and they will show up here.">
          <box className="installedListEmpty" style={{ marginTop: px(26) }}>
            <FrameButton
              width={px(300)}
              height={layout.buttonHeight}
              font={layout.buttonFont}
              label="Open Mods Folder"
              selected={focus === 0}
              onHover={() => onHover(0)}
              onPress={onOpenFolder}
            />
          </box>
        </EmptyState>
      </Panel>
    );
  }

  return (
    <Panel box={layout.list}>
      <List box={layout.listBody} gap={layout.rowGap}>
        {(rowWidth, view) =>
          mods.map((mod, index) => (
            <ModRow
              key={mod.id}
              mod={mod}
              index={index}
              width={rowWidth}
              height={layout.rowHeight}
              pitch={layout.rowHeight + layout.rowGap}
              font={layout.rowFont}
              orderWidth={layout.orderWidth}
              toggleWidth={layout.toggleWidth}
              toggleHeight={layout.toggleHeight}
              menuWidth={layout.menuWidth}
              detailsWidth={layout.detailsWidth}
              clipText={layout.clipRowText}
              selected={focus === index}
              picked={pickedId === mod.id}
              moving={moving && pickedId === mod.id}
              dim={moving && pickedId !== mod.id}
              canUp={index > 0}
              canDown={index < mods.length - 1}
              view={view}
              onHover={() => onHover(index)}
              onPress={() => onPress(index)}
              onToggle={() => onToggle(index)}
              onOpenMenu={() => onOpenMenu(index)}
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
