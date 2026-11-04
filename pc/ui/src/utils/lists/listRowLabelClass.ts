export function listRowLabelClass(selected: boolean, danger: boolean): string {
  if (danger) return "listRowLabel listRowLabelDanger";

  return selected ? "listRowLabel listRowLabelOn" : "listRowLabel";
}
