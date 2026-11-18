import { useRef, useState } from "react";
import type { CrNodeHandle } from "creact";
import { setFocus } from "creact";
import type { TBox } from "@/types/layout";
import { EKeyLayer } from "@/types/input";
import { Panel } from "@/components/panels/Panel";
import { List } from "@/components/lists/List";
import { useMenuKeys, useUiScale } from "@/hooks";
import { panelPadding } from "@/utils/panels/panelPadding";
import { useMapLoader } from "@/hooks/pause/useMapLoader";
import { pauseMapLoaderLayout } from "./pauseMapLoaderLayout";
import "./pauseMapLoaderPanel.css";

export interface IPauseMapLoaderPanelProps {
  box: TBox;
  onClose: () => void;
}

function boxStyle(box: TBox): { left: number; top: number; width: number; height: number } {
  return { left: box.left, top: box.top, width: box.width, height: box.height };
}

export function PauseMapLoaderPanel({ box }: IPauseMapLoaderPanelProps) {
  const ui = useUiScale();
  const { px } = ui;
  const { pad, top } = panelPadding(ui, true);
  const bottomPad = px(7) + px(10);
  const body = { left: pad, top, width: box.width - pad * 2, height: box.height - top - bottomPad };
  const layout = pauseMapLoaderLayout(ui, { left: 0, top: 0, width: body.width, height: body.height });
  const searchRef = useRef<CrNodeHandle>(null);
  const [searchFocused, setSearchFocused] = useState(false);

  const {
    state,
    categories,
    selectedCategory,
    setSelectedCategory,
    stageQuery,
    setStageQuery,
    filteredStages,
    selectedStage,
    setSelectedStageId,
    scan,
    selectedRoom,
    setSelectedRoomNo,
    selectedLayerNo,
    setSelectedLayerNo,
    customRoom,
    setCustomRoom,
    customSpawn,
    setCustomSpawn,
    customLayer,
    setCustomLayer,
    warpToRoom,
    warpCustom,
  } = useMapLoader();

  const roomCount = scan?.rooms?.length ?? 0;
  const roomCountLabel = roomCount === 1 ? "1 room" : `${roomCount} rooms`;
  const roomsTitle = selectedStage ? `${selectedStage.name} (${selectedStage.id})` : "Rooms";

  useMenuKeys(searchFocused, () => {}, EKeyLayer.Dialog);

  return (
    <box className="mapLoaderPanel" onClick={(e) => e.stopPropagation()}>
      <Panel box={box} title="Map Loader">
        <box className="mapLoaderBody" style={{ width: body.width, height: body.height }}>
          <box className="mapLoaderHeader" style={boxStyle(layout.header)}>
            <box className="mapLoaderCurrentInfo">
              <text className="mapLoaderStageTitle">
                {state?.friendlyStage ? `${state.friendlyStage} (${state.stage})` : (state?.stage ?? "---")}
              </text>
              <text className="mapLoaderLiveRoom">Live: Room {state?.liveRoom ?? 0}</text>
            </box>
          </box>
          <box className="mapLoaderHeaderRule" style={boxStyle(layout.headerRule)} />

          <box className="mapLoaderTabBar" style={boxStyle(layout.tabs)}>
            {categories.map((category) => {
              const active = category === selectedCategory;
              return (
                <box
                  key={category}
                  className={active ? "mapLoaderTab mapLoaderTabActive" : "mapLoaderTab"}
                  onClick={() => setSelectedCategory(category)}
                >
                  <text className="mapLoaderTabLabel">{category}</text>
                </box>
              );
            })}
          </box>

          <box
            className={searchFocused ? "mapLoaderSearch mapLoaderSearchFocused" : "mapLoaderSearch"}
            style={boxStyle(layout.search)}
            onClick={() => setFocus(searchRef.current)}
          >
            <textinput
              ref={searchRef}
              className="mapLoaderSearchInput"
              value={stageQuery}
              caretPos={stageQuery.length}
              placeholder="Search stages..."
              placeholderColor="rgba(140, 130, 110, 0.9)"
              focused={searchFocused}
              style={{ fontSize: px(13), color: "#fffaea", width: "100%", height: "100%" }}
              onFocus={() => setSearchFocused(true)}
              onBlur={() => setSearchFocused(false)}
              onTextInput={(event) => setStageQuery((value) => value + event.text)}
              onKeyDown={(event) => {
                if (event.key === "Backspace") setStageQuery((value) => value.slice(0, -1));
                else if (event.key === "Escape") {
                  if (stageQuery) setStageQuery("");
                  else setFocus(null);
                }
              }}
            />
          </box>

          <box className="mapLoaderColHeader" style={boxStyle(layout.stagesHeader)}>
            <box className="mapLoaderColHeaderTitles">
              <text className="mapLoaderColTitle">Stages</text>
              <text className="mapLoaderColCount">({filteredStages.length})</text>
            </box>
          </box>

          <List box={layout.stagesList} gap={2}>
            {(rowWidth) =>
              filteredStages.map((stage) => {
                const isSel = stage.id === selectedStage?.id;
                return (
                  <box
                    key={stage.id}
                    className={isSel ? "mapLoaderStageRow mapLoaderStageRowActive" : "mapLoaderStageRow"}
                    style={{ width: rowWidth }}
                    onClick={() => setSelectedStageId(stage.id)}
                  >
                    <box className="mapLoaderStageRowLeft">
                      <text className="mapLoaderStageRowId">{stage.id}</text>
                      <text className="mapLoaderStageRowName">{stage.name}</text>
                    </box>
                  </box>
                );
              })
            }
          </List>

          <box className="mapLoaderColHeader" style={boxStyle(layout.roomsHeader)}>
            <box className="mapLoaderColHeaderTitles">
              <text className="mapLoaderColTitle">{roomsTitle}</text>
              <text className="mapLoaderColCount">({roomCountLabel})</text>
            </box>
          </box>

          <List box={layout.roomsList} gap={4}>
            {(rowWidth) =>
              (scan?.rooms ?? []).map((room) => {
                const isSel = room.roomNo === selectedRoom?.roomNo;
                return (
                  <box
                    key={room.roomNo}
                    className={isSel ? "mapLoaderRoomCard mapLoaderRoomCardActive" : "mapLoaderRoomCard"}
                    style={{ width: rowWidth }}
                    onClick={() => setSelectedRoomNo(room.roomNo)}
                  >
                    <box className="mapLoaderRoomTop">
                      <box className="mapLoaderRoomInfo">
                        <text className="mapLoaderRoomNum">R{room.roomNo}</text>
                        <text className="mapLoaderRoomNameText">{room.name}</text>
                        {room.isBuggy && <box className="mapLoaderBugTag">Buggy</box>}
                      </box>
                      <box className="mapLoaderRoomActions">
                        <box
                          className="mapLoaderActionBtn"
                          onClick={() => {
                            warpToRoom(room, selectedLayerNo);
                          }}
                        >
                          <text className="mapLoaderActionBtnText">Warp</text>
                        </box>
                      </box>
                    </box>

                    {room.layers && room.layers.length > 0 && (
                      <box className="mapLoaderLayersList">
                        {room.layers.map((layer) => {
                          const activeLayer = isSel && selectedLayerNo === layer.layerNo;
                          return (
                            <box
                              key={layer.layerNo}
                              className={activeLayer ? "mapLoaderLayerPill mapLoaderLayerPillOn" : "mapLoaderLayerPill"}
                              onClick={() => {
                                setSelectedRoomNo(room.roomNo);
                                setSelectedLayerNo(layer.layerNo);
                                warpToRoom(room, layer.layerNo);
                              }}
                            >
                              {layer.name ? `${layer.name} (L${layer.layerNo})` : `L${layer.layerNo}`}
                            </box>
                          );
                        })}
                      </box>
                    )}
                  </box>
                );
              })
            }
          </List>

          <box className="mapLoaderFooterRule" style={boxStyle(layout.footerRule)} />
          <box className="mapLoaderFooterRow" style={boxStyle(layout.footerRow)}>
            <box className="mapLoaderSteppersGroup">
              <box className="mapLoaderStepperItem">
                <text className="mapLoaderStepLabel">Room</text>
                <box
                  className="mapLoaderStepBtn"
                  style={{ width: layout.footerStepSize, height: layout.footerStepSize }}
                  onClick={() => setCustomRoom((v) => Math.max(0, v - 1))}
                >
                  <text className="mapLoaderStepBtnGlyph">−</text>
                </box>
                <text className="mapLoaderStepVal">{customRoom}</text>
                <box
                  className="mapLoaderStepBtn"
                  style={{ width: layout.footerStepSize, height: layout.footerStepSize }}
                  onClick={() => setCustomRoom((v) => v + 1)}
                >
                  <text className="mapLoaderStepBtnGlyph">+</text>
                </box>
              </box>

              <box className="mapLoaderStepperItem">
                <text className="mapLoaderStepLabel">Spawn</text>
                <box
                  className="mapLoaderStepBtn"
                  style={{ width: layout.footerStepSize, height: layout.footerStepSize }}
                  onClick={() => setCustomSpawn((v) => Math.max(0, v - 1))}
                >
                  <text className="mapLoaderStepBtnGlyph">−</text>
                </box>
                <text className="mapLoaderStepVal">{customSpawn}</text>
                <box
                  className="mapLoaderStepBtn"
                  style={{ width: layout.footerStepSize, height: layout.footerStepSize }}
                  onClick={() => setCustomSpawn((v) => v + 1)}
                >
                  <text className="mapLoaderStepBtnGlyph">+</text>
                </box>
              </box>

              <box className="mapLoaderStepperItem">
                <text className="mapLoaderStepLabel">Layer</text>
                <box
                  className="mapLoaderStepBtn"
                  style={{ width: layout.footerStepSize, height: layout.footerStepSize }}
                  onClick={() => setCustomLayer((v) => Math.max(0, v - 1))}
                >
                  <text className="mapLoaderStepBtnGlyph">−</text>
                </box>
                <text className="mapLoaderStepVal">{customLayer}</text>
                <box
                  className="mapLoaderStepBtn"
                  style={{ width: layout.footerStepSize, height: layout.footerStepSize }}
                  onClick={() => setCustomLayer((v) => v + 1)}
                >
                  <text className="mapLoaderStepBtnGlyph">+</text>
                </box>
              </box>
            </box>

            <box className="mapLoaderActionBtn" style={{ height: layout.footerBtnHeight }} onClick={warpCustom}>
              <text className="mapLoaderActionBtnText">Custom Warp</text>
            </box>
          </box>
        </box>
      </Panel>
    </box>
  );
}
