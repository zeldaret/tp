import { EMapZone } from "@/types/mapLoader";
import type { TMapLoaderLayout, TMapNavigation } from "@/types/mapLoader";
import { useUiScale } from "@/hooks";
import { List } from "@/components/lists/List";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import { MapRow } from "./MapRow";
import { MapSearch } from "./MapSearch";
import { mapCutscenesLayout } from "./mapCutscenesLayout";

export interface IMapCutscenesTabProps {
  layout: TMapLoaderLayout;
  navigation: TMapNavigation;
}

export function MapCutscenesTab({ layout, navigation }: IMapCutscenesTabProps) {
  const ui = useUiScale();
  const { cutscenes } = useMapLoader();
  const areas = mapCutscenesLayout(ui, layout);

  return (
    <>
      <MapSearch
        box={areas.search}
        value={cutscenes.query}
        placeholder={`Search ${cutscenes.list.length} cutscenes...`}
        font={layout.searchFont}
        onChange={cutscenes.setQuery}
      />
      <List box={areas.list} gap={0}>
        {(rowWidth, view) =>
          cutscenes.list.map((cutscene) => (
            <MapRow
              key={`${cutscene.stage}:${cutscene.event}`}
              width={rowWidth}
              height={layout.rowHeight}
              font={layout.font}
              detailFont={layout.detailFont}
              label={cutscene.label}
              detail={`${cutscene.stageName} / ${cutscene.roomName}`}
              selected={cutscene === cutscenes.selected}
              focused={navigation.focus.zone === EMapZone.Primary && cutscene === cutscenes.selected}
              view={view}
              onPress={() => {
                cutscenes.select(cutscene);
                navigation.point(EMapZone.Primary);
              }}
            />
          ))
        }
      </List>
    </>
  );
}
