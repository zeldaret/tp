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
			__cr_bmg_setFlowNode(flowId, infIndex, text)
		else
			__cr_bmg_setFlow(flowId, text)
		end
		return true
	end

	local archive, msgId = parseArchiveKey(key)
	if archive and msgId then
		__cr_bmg_setArchive(archive, msgId, text)
		return true
	end

	local id = parseMsgId(key)
	if not id then
		return false
	end
	__cr_bmg_set(id, text)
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
	__cr_bmg_clear()
end

function J2D.setDebug(enabled: boolean)
	if __cr_bmg_setDebug then
		__cr_bmg_setDebug(enabled == true)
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
	if type(handlers) ~= "table" or not __cr_bmg_bindShop then
		return
	end
	__cr_bmg_bindShop(handlers)
end

J2D.bmg = {
	color = J2D.color,
	set = J2D.set,
	clear = J2D.clear,
	setDebug = J2D.setDebug,
	loadOverrides = J2D.loadOverrides,
	onShop = J2D.onShop,
}

return J2D
