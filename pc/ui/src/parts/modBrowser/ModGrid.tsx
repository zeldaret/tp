import type { TCatalogMessage, TCatalogRow, TModBrowserLayout } from "@/types/modBrowser";
import { EmptyState } from "@/components/panels/EmptyState";
import { ModCard } from "./ModCard";
import "./modGrid.css";

export interface IModGridProps {
  layout: TModBrowserLayout;
  rows: readonly TCatalogRow[];
  message: TCatalogMessage;
  loading: boolean;
  focus: number | null;
  onHover: (index: number) => void;
  onOpen: (index: number) => void;
}

export function ModGrid({ layout, rows, message, loading, focus, onHover, onOpen }: IModGridProps) {
  const { grid } = layout;

  if (rows.length === 0) return <EmptyState box={grid} title={message.title} body={message.body} />;

  return (
    <box className={loading ? "modGrid modGridLoading" : "modGrid"} style={{ left: grid.left, top: grid.top, width: grid.width, height: grid.height, gap: layout.gap }}>
      {rows.map((row, index) => (
        <ModCard
          key={row.mod.slug}
          row={row}
          width={layout.cardWidth}
          height={layout.cardHeight}
          coverHeight={layout.coverHeight}
          font={layout.font}
          focused={focus === index}
          onHover={() => onHover(index)}
          onOpen={() => onOpen(index)}
        />
      ))}
    </box>
  );
}
