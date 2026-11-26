import type { TBox } from "@/types/layout";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import "./mapCategoryTabs.css";

export interface IMapCategoryTabsProps {
  box: TBox;
}

export function MapCategoryTabs({ box }: IMapCategoryTabsProps) {
  const { stages } = useMapLoader();

  return (
    <box className="mapCategoryTabs" style={box}>
      {stages.categories.map((category) => (
        <box
          key={category.name}
          className={category.active ? "mapCategoryTab mapCategoryTabActive" : "mapCategoryTab"}
          onClick={() => stages.selectCategory(category)}
        >
          <text className="mapCategoryTabLabel">{category.name}</text>
        </box>
      ))}
    </box>
  );
}
