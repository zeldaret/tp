import { EFormFactor } from "@/types/engine";
import { EBrowseZone, ELoad, ESearchItem } from "@/types/modBrowser";
import type { TBrowseFilters, TBrowseFocus, TCatalogRow, TFilterOption, TModBrowserLayout, TModBrowserState } from "@/types/modBrowser";
import { useUiScale } from "@/hooks";
import { catalogMessage } from "@/utils/modBrowser/catalogMessage";
import { BrowseField } from "./BrowseField";
import { BrowseHeader } from "./BrowseHeader";
import { BrowsePager } from "./BrowsePager";
import { BrowseToolbar } from "./BrowseToolbar";
import { CategoryBar } from "./CategoryBar";
import { CategoryRail } from "./CategoryRail";
import { LabelPicker } from "./LabelPicker";
import { ModGrid } from "./ModGrid";
import { PhoneModGrid } from "./PhoneModGrid";

export interface IBrowseGridProps {
  layout: TModBrowserLayout;
  state: TModBrowserState | null;
  filters: TBrowseFilters;
  categories: readonly TFilterOption[];
  rows: readonly TCatalogRow[];
  focus: TBrowseFocus;
  editing: ESearchItem | null;
  codeText: string;
  pickerIndex: number | null;
  onCodeText: (text: string) => void;
  onSubmit: (item: ESearchItem) => void;
  onEditEnd: () => void;
  onPickerHover: (index: number) => void;
  onPress: (zone: EBrowseZone, index: number) => void;
}

export function BrowseGrid({
  layout,
  state,
  filters,
  categories,
  rows,
  focus,
  editing,
  codeText,
  pickerIndex,
  onCodeText,
  onSubmit,
  onEditEnd,
  onPickerHover,
  onPress,
}: IBrowseGridProps) {
  const { formFactor } = useUiScale();
  const phone = formFactor === EFormFactor.Phone;
  const Grid = phone ? PhoneModGrid : ModGrid;
  const focusIn = (zone: EBrowseZone): number | null => (focus.zone === zone && pickerIndex === null ? focus.indexOf(zone) : null);
  const searchFocus = focusIn(EBrowseZone.Search);

  return (
    <>
      {layout.showHeader && <BrowseHeader layout={layout} total={state?.listing.total ?? 0} />}
      <BrowseField
        box={layout.code}
        font={layout.smallFont}
        value={codeText}
        placeholder={phone ? "Code or link" : "Have a code? K7Q-2XP or a link"}
        selected={searchFocus === ESearchItem.Code}
        editing={editing === ESearchItem.Code}
        onChange={onCodeText}
        onSubmit={() => onSubmit(ESearchItem.Code)}
        onHover={() => focus.focus(EBrowseZone.Search, ESearchItem.Code)}
        onEditEnd={onEditEnd}
      />
      <BrowseField
        box={layout.search}
        font={layout.searchFont}
        value={filters.search.text}
        placeholder="Search mods, authors, labels"
        selected={searchFocus === ESearchItem.Search}
        editing={editing === ESearchItem.Search}
        onChange={filters.search.setText}
        onSubmit={() => onSubmit(ESearchItem.Search)}
        onHover={() => focus.focus(EBrowseZone.Search, ESearchItem.Search)}
        onEditEnd={onEditEnd}
      />
      {phone ? (
        <CategoryRail
          box={layout.categories}
          font={layout.smallFont}
          rowHeight={layout.categoryHeight}
          categories={categories}
          selected={filters.category.selected}
          focus={focusIn(EBrowseZone.Categories)}
          onHover={(index) => focus.focus(EBrowseZone.Categories, index)}
          onSelect={filters.category.select}
        />
      ) : (
        <CategoryBar
          box={layout.categories}
          font={layout.smallFont}
          categories={categories}
          selected={filters.category.selected}
          focus={focusIn(EBrowseZone.Categories)}
          onHover={(index) => focus.focus(EBrowseZone.Categories, index)}
          onSelect={filters.category.select}
        />
      )}
      <BrowseToolbar
        box={layout.toolbar}
        font={layout.smallFont}
        showStatus={layout.showStatus}
        filters={filters}
        listing={state?.listing}
        focus={focusIn(EBrowseZone.Toolbar)}
        onHover={(item) => focus.focus(EBrowseZone.Toolbar, item)}
        onPress={(item) => onPress(EBrowseZone.Toolbar, item)}
      />
      <Grid
        layout={layout}
        rows={rows}
        message={catalogMessage(state)}
        loading={state?.listing.load === ELoad.Loading}
        focus={focusIn(EBrowseZone.Grid)}
        onHover={(index) => focus.focus(EBrowseZone.Grid, index)}
        onOpen={(index) => onPress(EBrowseZone.Grid, index)}
      />
      <BrowsePager
        box={layout.pager}
        font={layout.smallFont}
        buttonWidth={layout.pagerButtonWidth}
        gap={layout.pagerGap}
        listing={state?.listing}
        focus={focusIn(EBrowseZone.Pager)}
        onHover={(item) => focus.focus(EBrowseZone.Pager, item)}
        onTurn={filters.turnPage}
      />
      {pickerIndex !== null && (
        <LabelPicker
          box={layout.grid}
          font={layout.smallFont}
          chipHeight={layout.chipHeight}
          chipRadius={layout.chipRadius}
          labels={state?.labels ?? []}
          selected={filters.labels.selected}
          focus={pickerIndex}
          onHover={onPickerHover}
          onToggle={filters.labels.toggle}
        />
      )}
    </>
  );
}
