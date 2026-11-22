import type { TGameItem } from "@/types/icons";
import "./itemIcon.css";

export interface IItemIconProps {
  item: TGameItem;
  size: number;
  dim?: boolean;
}

export function ItemIcon({ item, size, dim = false }: IItemIconProps) {
  return <image className={dim ? "itemIcon itemIconDim" : "itemIcon"} src={`game/items/${item}.png`} style={{ width: size, height: size }} />;
}
