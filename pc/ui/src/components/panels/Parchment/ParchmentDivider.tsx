import { useParchmentScale } from "./parchmentScale";

export function ParchmentDivider() {
  const { gap } = useParchmentScale();

  return <box className="parchmentDivider" style={{ marginTop: Math.round(gap / 2), marginBottom: gap }} />;
}
