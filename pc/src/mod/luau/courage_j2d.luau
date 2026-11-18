return function(natives)
natives = natives or {}
local J2D = {}

local COLOR_BY_NAME = {
	white = "\x1A\x06\xFF\x00\x00\x00",
	red = "\x1A\x06\xFF\x00\x00\x01",
	green = "\x1A\x06\xFF\x00\x00\x02",
	blue = "\x1A\x06\xFF\x00\x00\x03",
	yellow = "\x1A\x06\xFF\x00\x00\x04",
	light_blue = "\x1A\x06\xFF\x00\x00\x05",
	purple = "\x1A\x06\xFF\x00\x00\x06",
	orange = "\x1A\x06\xFF\x00\x00\x08",
	dark_green = "\x1A\x06\xFF\x00\x00\x09",
	sky_blue = "\x1A\x06\xFF\x00\x00\x0A",
	silver = "\x1A\x06\xFF\x00\x00\x0B",
	end_menu = "\x1A\x05\x00\x00\x20",
}

local function parseMsgId(key): number?
	if type(key) == "number" then
		return key
	end
	if type(key) ~= "string" then
		return nil
	end
	local trimmed = string.match(key, "^%s*(.-)%s*$")

	if string.match(trimmed, "^[Ff]low:") then
		return nil
	end
	if string.match(trimmed, "^[Aa]rc:") then
		return nil
	end

	if string.sub(trimmed, 1, 2) == "0x" or string.sub(trimmed, 1, 2) == "0X" then
		return tonumber(trimmed, 16)
	end
	return tonumber(trimmed)
end

local function parseFlowKey(key): (number?, number?)
	if type(key) ~= "string" then
		return nil, nil
	end
	local flowId, infIndex = string.match(key, "^[Ff]low:(0[xX]?%x+):(%d+)$")
	if flowId and infIndex then
		return tonumber(flowId, 16), tonumber(infIndex)
	end
	flowId = string.match(key, "^[Ff]low:(0[xX]?%x+)$")
	if flowId then
		return tonumber(flowId, 16), nil
	end
	return nil, nil
end

local function parseArchiveKey(key): (number?, number?)
	if type(key) ~= "string" then
		return nil, nil
	end
	local archive, msgId = string.match(key, "^[Aa]rc:(%d+):(0[xX]?%x+)$")
	if archive and msgId then
		return tonumber(archive), tonumber(msgId, 16)
	end
	return nil, nil
end

local function applyOverride(key, text: string): boolean
	if type(text) ~= "string" then
		return false
	end

	local flowId, infIndex = parseFlowKey(key)
	if flowId then
		if infIndex then
			if natives.setFlowNode then natives.setFlowNode(flowId, infIndex, text) end
		else
			if natives.setFlow then natives.setFlow(flowId, text) end
		end
		return true
	end

	local archive, msgId = parseArchiveKey(key)
	if archive and msgId then
		if natives.setArchive then natives.setArchive(archive, msgId, text) end
		return true
	end

	local id = parseMsgId(key)
	if not id then
		return false
	end
	if natives.set then natives.set(id, text) end
	return true
end

function J2D.color(name: string): string
	local code = COLOR_BY_NAME[name]
	if not code then
		error("Courage.J2D.color: unknown color '" .. tostring(name) .. "'", 2)
	end
	return code
end

function J2D.set(key, text: string)
	if not applyOverride(key, text) then
		error("Courage.J2D.set: invalid key '" .. tostring(key) .. "'", 2)
	end
end

function J2D.clear()
	if natives.clear then
		natives.clear()
	end
end

function J2D.setDebug(enabled: boolean)
	if natives.setDebug then
		natives.setDebug(enabled == true)
	end
end

function J2D.loadOverrides(overrides)
	if type(overrides) ~= "table" then
		return 0
	end

	local loaded = 0
	for key, text in pairs(overrides) do
		if type(text) == "string" and text ~= "" and applyOverride(key, text) then
			loaded += 1
		end
	end
	return loaded
end

function J2D.onShop(handlers)
	if type(handlers) ~= "table" or not natives.bindShop then
		return
	end
	natives.bindShop(handlers)
end

J2D.bmg = {
	color = J2D.color,
	set = J2D.set,
	clear = J2D.clear,
	setDebug = J2D.setDebug,
	loadOverrides = J2D.loadOverrides,
	onShop = J2D.onShop,
}

J2D.BMG = J2D.bmg

local Map = {}

function Map.setVisible(visible: boolean)
	if natives.mapSetMinimapVisible then
		natives.mapSetMinimapVisible(visible == true)
	end
end

function Map.isVisible(): boolean
	if natives.mapIsMinimapVisible then
		return natives.mapIsMinimapVisible()
	end
	return true
end

function Map.isShown(): boolean
	if natives.mapIsShown then
		return natives.mapIsShown()
	end
	return false
end

function Map.getPlayerPos()
	if natives.mapGetPlayerPos then
		return natives.mapGetPlayerPos()
	end
	return { x = 0, y = 0, z = 0, angle = 0 }
end

function Map.getBounds()
	if natives.mapGetMinimapBounds then
		return natives.mapGetMinimapBounds()
	end
	return nil
end

function Map.getStageInfo()
	if natives.mapGetStageInfo then
		return natives.mapGetStageInfo()
	end
	return { roomNo = -1, floorNo = 0, floorDecided = false }
end

function Map.isVisitedRoom(roomNo: number): boolean
	if natives.mapIsVisitedRoom then
		return natives.mapIsVisitedRoom(roomNo)
	end
	return false
end

function Map.getRoomData(roomNo: number)
	if natives.mapGetRoomData then
		return natives.mapGetRoomData(roomNo)
	end
	return nil
end

J2D.map = Map
J2D.Map = Map

return J2D
end
