import type { TMapColumnLayout } from "@/types/mapLoader";
import { List } from "@/components/lists/List";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import { roomCountLabel } from "@/utils/mapLoader/roomCountLabel";
import { MapColumnHeader } from "./MapColumnHeader";
import { MapRoomCard } from "./MapRoomCard";

export interface IMapRoomListProps {
  layout: TMapColumnLayout;
}

export function MapRoomList({ layout }: IMapRoomListProps) {
  const { stages, rooms } = useMapLoader();
  const stage = stages.selected;

  return (
    <>
      <MapColumnHeader box={layout.header} title={stage ? `${stage.name} (${stage.id})` : "Rooms"} count={roomCountLabel(rooms.list.length)} />
      <List box={layout.list} gap={4}>
        {(rowWidth) => rooms.list.map((room) => <MapRoomCard key={room.roomNo} room={room} width={rowWidth} />)}
      </List>
    </>
  );
}
