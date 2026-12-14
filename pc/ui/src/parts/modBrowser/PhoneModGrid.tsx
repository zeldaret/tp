import type { TCatalogMessage, TCatalogRow, TModBrowserLayout } from "@/types/modBrowser";
import { List } from "@/components/lists/List";
import { EmptyState } from "@/components/panels/EmptyState";
import { PhoneModCard } from "./PhoneModCard";
import "./phoneModGrid.css";

export interface IPhoneModGridProps {
  layout: TModBrowserLayout;
  rows: readonly TCatalogRow[];
  message: TCatalogMessage;
  loading: boolean;
  focus: number | null;
  onHover: (index: number) => void;
  onOpen: (index: number) => void;
}

export function PhoneModGrid({ layout, rows, message, loading, focus, onHover, onOpen }: IPhoneModGridProps) {
  const { grid, columns, gap } = layout;

  if (rows.length === 0) return <EmptyState box={grid} title={message.title} body={message.body} />;

  return (
    <box className={loading ? "phoneModGrid phoneModGridLoading" : "phoneModGrid"} style={{ left: grid.left, top: grid.top, width: grid.width, height: grid.height }}>
      <List box={{ left: 0, top: 0, width: grid.width, height: grid.height }} gap={gap}>
        {(rowWidth, view) => (
          <box className="phoneModGridWrap" style={{ width: rowWidth, gap }}>
            {rows.map((row, index) => (
              <PhoneModCard
                key={row.mod.slug}
                row={row}
                width={Math.floor((rowWidth - gap * (columns - 1)) / columns)}
                height={layout.cardHeight}
                coverWidth={layout.coverWidth}
                font={layout.font}
                smallFont={layout.smallFont}
                focused={focus === index}
                view={view}
                onHover={() => onHover(index)}
                onOpen={() => onOpen(index)}
              />
            ))}
          </box>
        )}
      </List>
    </box>
  );
}
