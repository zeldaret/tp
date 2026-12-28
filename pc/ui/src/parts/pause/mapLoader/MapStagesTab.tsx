import { EMapZone } from "@/types/mapLoader";
import type { TMapLoaderLayout, TMapNavigation } from "@/types/mapLoader";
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
  navigation: TMapNavigation;
}

export function MapStagesTab({ layout, navigation }: IMapStagesTabProps) {
  const ui = useUiScale();
  const { stages, rooms } = useMapLoader();
  const columns = mapStagesLayout(ui, layout);
  const { rowHeight, headerHeight, font } = layout;
  const headerFont = Math.round(font * 0.78);
  const { zone } = navigation.focus;

  return (
    <>
      <MapSearch box={columns.search} value={stages.query} placeholder={`Search ${stages.count} stages...`} font={layout.searchFont} onChange={stages.setQuery} />
      <List box={columns.stages} gap={0}>
        {(rowWidth, view) =>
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
                focused={zone === EMapZone.Primary && stage.id === stages.selected?.id}
                view={view}
                onPress={() => {
                  stages.select(stage);
                  navigation.point(EMapZone.Primary);
                }}
              />
            )),
          ])
        }
      </List>
      <box className="mapStagesTabHeader" style={columns.roomsHeader}>
        <MapColumnHeader width={columns.roomsHeader.width} height={headerHeight} font={headerFont} label="Rooms" />
      </box>
      <List box={columns.rooms} gap={0}>
        {(rowWidth, view) =>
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
              focused={zone === EMapZone.Rooms && room === rooms.selected}
              view={view}
              onPress={() => {
                rooms.select(room);
                navigation.point(EMapZone.Rooms);
              }}
            />
          ))
        }
      </List>
      <box className="mapStagesTabHeader" style={columns.layersHeader}>
        <MapColumnHeader width={columns.layersHeader.width} height={headerHeight} font={headerFont} label="Layers" />
      </box>
      <List box={columns.layers} gap={0}>
        {(rowWidth, view) =>
          (rooms.selected?.layers ?? []).map((layer) => (
            <MapRow
              key={layer.layerNo}
              width={rowWidth}
              height={rowHeight}
              font={font}
              detailFont={layout.detailFont}
              label={layer.name || `Layer ${layer.layerNo}`}
              detail={`L${layer.layerNo}`}
              selected={layer.layerNo === rooms.target.layer}
              danger={layer.isBuggy}
              focused={zone === EMapZone.Layers && layer.layerNo === rooms.target.layer}
              view={view}
              onPress={() => {
                rooms.selectLayer(layer);
                navigation.point(EMapZone.Layers);
              }}
            />
          ))
        }
      </List>
    </>
  );
}
