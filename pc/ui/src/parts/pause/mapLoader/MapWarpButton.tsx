import "./mapWarpButton.css";

export interface IMapWarpButtonProps {
  label: string;
  height?: number;
  onPress: () => void;
}

export function MapWarpButton({ label, height, onPress }: IMapWarpButtonProps) {
  return (
    <box className="mapWarpButton" style={{ height }} onClick={onPress}>
      <text className="mapWarpButtonLabel">{label}</text>
    </box>
  );
}
