import type { TMapRoom } from "@/types/mapLoader";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import { defaultLayer } from "@/utils/mapLoader/defaultLayer";
import { MapLayerPill } from "./MapLayerPill";
import { MapWarpButton } from "./MapWarpButton";
import "./mapRoomCard.css";

export interface IMapRoomCardProps {
  room: TMapRoom;
  width: number;
}

export function MapRoomCard({ room, width }: IMapRoomCardProps) {
  const { rooms } = useMapLoader();
  const selected = room === rooms.selected;

  return (
    <box className={selected ? "mapRoomCard mapRoomCardActive" : "mapRoomCard"} style={{ width }} onClick={() => rooms.select(room)}>
      <box className="mapRoomCardTop">
        <box className="mapRoomCardInfo">
          <text className="mapRoomCardNumber">R{room.roomNo}</text>
          <text className="mapRoomCardName">{room.name}</text>
          {room.isBuggy && <text className="mapRoomCardBuggy">Buggy</text>}
        </box>
        <MapWarpButton label="Warp" onPress={() => rooms.warp(room)} />
      </box>
      {room.layers.length > 0 && (
        <box className="mapRoomCardLayers">
          {room.layers.map((layer) => (
            <MapLayerPill
              key={layer.layerNo}
              layer={layer}
              active={selected && layer.layerNo === defaultLayer(room)}
              onPress={() => rooms.pickLayer(room, layer)}
            />
          ))}
        </box>
      )}
    </box>
  );
}
