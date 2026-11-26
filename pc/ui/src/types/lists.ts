export type TMoveMode<TItem> = {
  items: TItem[];
  picked: TItem | null;
  index: number;
  startIndex: number;
  dragging: boolean;
  start: (index: number) => void;
  startDrag: (index: number) => void;
  shift: (delta: number) => void;
  moveTo: (index: number) => void;
  place: () => void;
  cancel: () => void;
};
