import type { TBox } from "@/types/layout";
import type { TFilterOption } from "@/types/modBrowser";
import { List } from "@/components/lists/List";
import { CategoryRailItem } from "./CategoryRailItem";

export interface ICategoryRailProps {
  box: TBox;
  font: number;
  rowHeight: number;
  categories: readonly TFilterOption[];
  selected: string;
  focus: number | null;
  onHover: (index: number) => void;
  onSelect: (slug: string) => void;
}

export function CategoryRail({ box, font, rowHeight, categories, selected, focus, onHover, onSelect }: ICategoryRailProps) {
  return (
    <List box={box} gap={0}>
      {(rowWidth, view) =>
        categories.map((category, index) => (
          <CategoryRailItem
            key={category.slug || "all"}
            category={category}
            width={rowWidth}
            height={rowHeight}
            font={font}
            active={category.slug === selected}
            focused={focus === index}
            view={view}
            onHover={() => onHover(index)}
            onSelect={() => onSelect(category.slug)}
          />
        ))
      }
    </List>
  );
}
