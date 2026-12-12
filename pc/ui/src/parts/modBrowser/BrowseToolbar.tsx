import type { TBox } from "@/types/layout";
import { EToolbarItem } from "@/types/modBrowser";
import type { TBrowseFilters, TCatalogListing } from "@/types/modBrowser";
import { useUiScale } from "@/hooks";
import { listingStatus } from "@/utils/modBrowser/listingStatus";
import "./browseToolbar.css";

export interface IBrowseToolbarProps {
  box: TBox;
  font: number;
  showStatus: boolean;
  filters: TBrowseFilters;
  listing: TCatalogListing | undefined;
  focus: number | null;
  onHover: (item: EToolbarItem) => void;
  onPress: (item: EToolbarItem) => void;
}

export function BrowseToolbar({ box, font, showStatus, filters, listing, focus, onHover, onPress }: IBrowseToolbarProps) {
  const { px } = useUiScale();
  const chipStyle = { height: box.height, paddingLeft: px(14), paddingRight: px(14), marginRight: px(10), borderRadius: px(8) };
  const chipClass = (item: EToolbarItem, on: boolean): string =>
    ["browseToolbarChip", on && "browseToolbarChipOn", focus === item && "browseToolbarChipFocused"].filter(Boolean).join(" ");
  const labelCount = filters.labels.selected.length;

  return (
    <box className="browseToolbar" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      <box className={chipClass(EToolbarItem.Sort, false)} style={chipStyle} onPointerEnter={() => onHover(EToolbarItem.Sort)} onClick={() => onPress(EToolbarItem.Sort)}>
        <text className="browseToolbarDim" style={{ fontSize: font, marginRight: px(8) }}>
          Sort
        </text>
        <text className="browseToolbarText" style={{ fontSize: font }}>
          {filters.sort.label}
        </text>
      </box>
      <box className={chipClass(EToolbarItem.Labels, labelCount > 0)} style={chipStyle} onPointerEnter={() => onHover(EToolbarItem.Labels)} onClick={() => onPress(EToolbarItem.Labels)}>
        <text className="browseToolbarText" style={{ fontSize: font }}>
          Labels
        </text>
        {labelCount > 0 && (
          <box className="browseToolbarBadge" style={{ marginLeft: px(8), paddingLeft: px(7), paddingRight: px(7), borderRadius: px(9) }}>
            <text className="browseToolbarBadgeText" style={{ fontSize: Math.round(font * 0.8) }}>
              {String(labelCount)}
            </text>
          </box>
        )}
      </box>
      <box
        className={chipClass(EToolbarItem.Official, filters.official.on)}
        style={chipStyle}
        onPointerEnter={() => onHover(EToolbarItem.Official)}
        onClick={() => onPress(EToolbarItem.Official)}
      >
        <text className="browseToolbarText" style={{ fontSize: font }}>
          Official only
        </text>
      </box>
      {showStatus && <box className="browseToolbarSpacer" />}
      {showStatus && (
        <text className="browseToolbarDim" style={{ fontSize: font }}>
          {listingStatus(listing)}
        </text>
      )}
    </box>
  );
}
