import type { TMapColumnLayout } from "@/types/mapLoader";
import { List } from "@/components/lists/List";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import { MapColumnHeader } from "./MapColumnHeader";
import { MapStageRow } from "./MapStageRow";

export interface IMapStageListProps {
  layout: TMapColumnLayout;
}

export function MapStageList({ layout }: IMapStageListProps) {
  const { stages } = useMapLoader();

  return (
    <>
      <MapColumnHeader box={layout.header} title="Stages" count={String(stages.list.length)} />
      <List box={layout.list} gap={2}>
        {(rowWidth) =>
          stages.list.map((stage) => (
            <MapStageRow
              key={stage.id}
              stage={stage}
              width={rowWidth}
              selected={stage.id === stages.selected?.id}
              onPress={() => stages.select(stage)}
            />
          ))
        }
      </List>
    </>
  );
}
