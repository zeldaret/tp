export type TMoveMode<TItem> = {
  items: TItem[];
  picked: TItem | null;
  index: number;
  startIndex: number;
  start: (index: number) => void;
  shift: (delta: number) => void;
  place: () => void;
  cancel: () => void;
  reorder: (from: number, to: number) => void;
};
