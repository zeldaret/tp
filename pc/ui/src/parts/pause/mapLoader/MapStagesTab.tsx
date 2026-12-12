import type { TMapLoaderLayout } from "@/types/mapLoader";
import { useUiScale } from "@/hooks";
import { List } from "@/components/lists/List";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import { MapColumnHeader } from "./MapColumnHeader";
import { MapRow } from "./MapRow";
import { MapSearch } from "./MapSearch";
import { mapStagesLayout } from "./mapStagesLayout";
import "./mapStagesTab.css";

export interface IMapStagesTabProps {
  layout: TMapLoaderLayout;
}

export function MapStagesTab({ layout }: IMapStagesTabProps) {
  const ui = useUiScale();
  const { stages, rooms } = useMapLoader();
  const columns = mapStagesLayout(ui, layout);
  const { rowHeight, headerHeight, font } = layout;
  const headerFont = Math.round(font * 0.78);

  return (
    <>
      <MapSearch box={columns.search} value={stages.query} placeholder={`Search ${stages.count} stages...`} font={layout.searchFont} onChange={stages.setQuery} />
      <List box={columns.stages} gap={0}>
        {(rowWidth) =>
          stages.groups.map((group) => [
            <MapColumnHeader key={`header:${group.category}`} width={rowWidth} height={headerHeight} font={headerFont} label={group.category} />,
            ...group.stages.map((stage) => (
              <MapRow
                key={stage.id}
                width={rowWidth}
                height={rowHeight}
                font={font}
                detailFont={layout.detailFont}
                label={stage.name}
                detail={stage.id}
                selected={stage.id === stages.selected?.id}
                onPress={() => stages.select(stage)}
              />
            )),
          ])
        }
      </List>
      <box className="mapStagesTabHeader" style={columns.roomsHeader}>
        <MapColumnHeader width={columns.roomsHeader.width} height={headerHeight} font={headerFont} label="Rooms" />
      </box>
      <List box={columns.rooms} gap={0}>
        {(rowWidth) =>
          rooms.list.map((room) => (
            <MapRow
              key={room.roomNo}
              width={rowWidth}
              height={rowHeight}
              font={font}
              detailFont={layout.detailFont}
              label={room.name}
              detail={`R${room.roomNo}`}
              selected={room === rooms.selected}
              danger={room.isBuggy}
              onPress={() => rooms.select(room)}
            />
          ))
        }
      </List>
    </>
  );
}
