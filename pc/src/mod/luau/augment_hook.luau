local N = require("Augment.Native")

local fieldCache = {}
local function fieldsOf(struct)
	local c = fieldCache[struct]
	if not c then
		c = {}
		for _, f in ipairs(N.fields(struct)) do
			c[f.name] = f
		end
		fieldCache[struct] = c
	end
	return c
end

local enumCache = {}
local function enumOf(qualified)
	local c = enumCache[qualified]
	if c == nil then
		local vals = N.enumValues(qualified)
		c = (next(vals) ~= nil) and vals or false
		enumCache[qualified] = c
	end
	return c
end

local View
local function readField(ptr, f, baseOff)
	local off = baseOff + f.offset
	if f.kind:sub(1, 7) == "struct:" then
		return View(f.kind:sub(8), ptr, off)
	elseif f.kind == "str" then
		return N.readStr(ptr, off, f.len)
	elseif f.view ~= "" then
		return View(f.view, N.read(ptr, off, "ptr"))
	else
		return N.read(ptr, off, f.kind)
	end
end

local function levenshtein(a, b)
	local la, lb = #a, #b
	if la == 0 then
		return lb
	end
	if lb == 0 then
		return la
	end
	local prev = {}
	for j = 0, lb do
		prev[j] = j
	end
	for i = 1, la do
		local cur = { [0] = i }
		local ca = a:sub(i, i)
		for j = 1, lb do
			local cb = b:sub(j, j)
			local cost = (ca == cb) and 0 or 1
			cur[j] = math.min(prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + cost)
		end
		prev = cur
	end
	return prev[lb]
end

local function sortedKeys(t)
	local keys = {}
	for k in pairs(t) do
		keys[#keys + 1] = k
	end
	table.sort(keys)
	return keys
end

local function suggest(name, candidates)
	local lname = name:lower()
	local best, bestDist
	for _, cand in ipairs(candidates) do
		local d = levenshtein(lname, cand:lower())
		if bestDist == nil or d < bestDist then
			bestDist, best = d, cand
		end
	end
	if best and bestDist <= math.max(2, math.floor(#name * 0.4)) then
		return best
	end
	return nil
end

local function notFoundError(label, k, candidates, level)
	local msg = label .. " '" .. tostring(k) .. "'"
	if #candidates == 0 then
		msg = msg .. " (struct has no known fields at all... wrong view/self type?)"
	else
		local hint = suggest(tostring(k), candidates)
		if hint then
			msg = msg .. " (did you mean '" .. hint .. "'?)"
		end
		msg = msg .. "\nvalid: " .. table.concat(candidates, ", ")
	end
	error(msg, level)
end

View = function(struct, ptr, baseOff)
	if ptr == nil then
		return nil
	end
	baseOff = baseOff or 0
	local flds = fieldsOf(struct)
	local fieldNames
	return setmetatable({}, {
		__index = function(_, k)
			if k == "__fields" then
				fieldNames = fieldNames or sortedKeys(flds)
				return fieldNames
			end
			local f = flds[k]
			if f then
				return readField(ptr, f, baseOff)
			end
			local e = enumOf(struct .. "::" .. k)
			if e then
				return e
			end
			fieldNames = fieldNames or sortedKeys(flds)
			notFoundError(struct .. " has no field/enum", k, fieldNames, 2)
		end,
		__newindex = function(_, k, v)
			local f = flds[k]
			if not f then
				fieldNames = fieldNames or sortedKeys(flds)
				notFoundError(struct .. " has no writable field", k, fieldNames, 2)
			end
			if f.kind:sub(1, 7) == "struct:" then
				error("cannot assign whole struct field '" .. tostring(k) .. "'; set its sub-fields", 2)
			end
			local off = baseOff + f.offset
			if f.kind == "str" then
				N.writeStr(ptr, off, f.len, v)
			else
				N.write(ptr, off, f.kind, v)
			end
		end,
	})
end

local function structName(kind)
	if kind:sub(1, 7) == "struct:" then
		return kind:sub(8)
	end
	return nil
end

local function pickSelfView(declaredSelf, params)
	if declaredSelf ~= "" and next(fieldsOf(declaredSelf)) ~= nil then
		return declaredSelf
	end
	local p0 = params[1]
	if p0 and p0.view ~= "" and next(fieldsOf(p0.view)) ~= nil then
		return p0.view
	end
	return declaredSelf
end

local function parseItaniumParamSegment(s)
	if s == "" then
		return nil, s
	end
	local c = s:sub(1, 1)
	if c == "P" then
		s = s:sub(2)
		while s:sub(1, 1) == "r" or s:sub(1, 1) == "V" do
			s = s:sub(2)
		end
		local n, rest = s:match("^(%d+)(.+)$")
		if not n then
			return nil, ""
		end
		n = tonumber(n)
		return rest:sub(1, n), rest:sub(n + 1)
	end
	if c:match("[iuxcsbv]") then
		return nil, s:sub(2)
	end
	local n, rest = s:match("^(%d+)(.+)$")
	if n then
		n = tonumber(n)
		return nil, rest:sub(n + 1)
	end
	return nil, s:sub(2)
end

local function ptrViewsFromMangled(mangled)
	if not mangled then
		return {}
	end
	local s = mangled:gsub("^_+", "")
	if s:sub(1, 1) ~= "Z" then
		return {}
	end
	s = s:sub(2)
	if s:sub(1, 1):match("[LGK]") then
		s = s:sub(2)
	end
	local n, rest = s:match("^(%d+)(.+)$")
	if not n then
		return {}
	end
	s = rest:sub(tonumber(n) + 1)
	local views = {}
	while s ~= "" do
		local view
		view, s = parseItaniumParamSegment(s)
		if view then
			views[#views + 1] = view
		end
	end
	return views
end

local function effectiveArgView(argView, mangled, ptrIndex)
	if argView ~= "" and next(fieldsOf(argView)) ~= nil then
		return argView
	end
	local inferred = ptrViewsFromMangled(mangled)[ptrIndex]
	if inferred and next(fieldsOf(inferred)) ~= nil then
		return inferred
	end
	return argView
end

local function specFor(mangled)
	local byName = {}
	local params = N.params(mangled)
	local ptrIndex = 0
	for i, p in ipairs(params) do
		local nm = (p.name ~= "" and p.name) or ("arg" .. (i - 1))
		local view = p.view
		if p.kind == "ptr" then
			ptrIndex = ptrIndex + 1
			view = effectiveArgView(p.view, mangled, ptrIndex)
		end
		byName[nm] = { index = i - 1, kind = p.kind, view = view }
	end

	local selfView = pickSelfView(N.selfView(mangled), params)

	local keys = { "self", "ret", "cancelled" }
	for name in pairs(byName) do
		keys[#keys + 1] = name
	end
	table.sort(keys)

	return { byName = byName, selfView = selfView, ret = N.retKind(mangled), keys = keys }
end

local RAW, STATE, CACHE = {}, {}, {}

local function ctxMeta(spec)
	local mt = spec.mt
	if mt then
		return mt
	end
	mt = {
		__index = function(t, k)
			local state = t[STATE]
			if k == "cancelled" then
				return state.cancelled
			end
			local raw = t[RAW]
			local cache = t[CACHE]
			if k == "self" then
				if cache.self == nil and spec.selfView ~= "" then
					cache.self = View(spec.selfView, raw.self)
				end
				return cache.self
			end
			if k == "ret" then
				local sn = structName(spec.ret)
				if sn then
					if cache.ret == nil then
						cache.ret = View(sn, raw.ret)
					end
					return cache.ret
				end
				if spec.ret == "void" then
					return nil
				end
				return N.read(raw.ret, 0, spec.ret)
			end
			local a = spec.byName[k]
			if a then
				local sn2 = structName(a.kind)
				if sn2 then
					if cache[k] == nil then
						cache[k] = View(sn2, N.argptr(a.index))
					end
					return cache[k]
				end
				if a.view ~= "" then
					if cache[k] == nil then
						local ptr = N.arg(a.index, "ptr")
						if next(fieldsOf(a.view)) ~= nil then
							cache[k] = View(a.view, ptr)
						else
							cache[k] = ptr
						end
					end
					return cache[k]
				end
				return N.arg(a.index, a.kind)
			end
			notFoundError("ctx has no field", k, spec.keys, 2)
		end,
		__newindex = function(t, k, v)
			local state = t[STATE]
			if k == "cancelled" then
				state.cancelled = v and true or false; return
			end
			if k == "ret" then
				local sn = structName(spec.ret)
				if sn then
					return
				end
				if spec.ret ~= "void" then
					N.write(t[RAW].ret, 0, spec.ret, v)
				end
				return
			end
			local a = spec.byName[k]
			if a and structName(a.kind) == nil and a.view == "" then
				N.setArg(a.index, a.kind, v)
				return
			end
			notFoundError("ctx field", k, spec.keys, 2)
		end,
	}
	spec.mt = mt
	return mt
end

local function makeCtx(spec, raw)
	local state = { cancelled = raw.cancelled }
	local ctx = { [RAW] = raw, [STATE] = state, [CACHE] = {} }
	setmetatable(ctx, ctxMeta(spec))
	return ctx, state
end

local function makeHandle(mangled, once, flat)
	local spec = specFor(mangled)
	local h = {}

	local function add(phase, fn, priority, tag)
		if type(fn) ~= "function" then
			error("Hook: " .. phase .. " expects a function", 3)
		end
		local reg = setmetatable({}, { __index = h })
		local fired = false
		local id, err = N.register(mangled, phase, function(raw)
			if once and fired then
				return raw.cancelled
			end
			fired = true
			local ctx, state = makeCtx(spec, raw)
			fn(ctx)
			if once then
				reg:remove()
			end
			return state.cancelled
		end, priority, tag)
		if not id then
			error("Hook: " .. tostring(err), 3)
		end
		reg.id = id
		function reg.remove(_)
			if not reg.id then
				return true
			end
			if N.unregister(reg.id) then
				reg.id = nil
				return true
			end
			return false
		end
		return reg
	end

	h.before = function(_, fn, priority, tag) return add("before", fn, priority, tag)
	end
	h.after = function(_, fn, priority, tag) return add("after", fn, priority, tag)
	end
	h.replace = function(_, fn, priority, tag) return add("replace", fn, priority, tag)
	end
	h.once = function(_) return makeHandle(mangled, true, flat)
	end
	h.sig = function(_, sig)
		if not flat then
			return h
		end
		local mg = N.resolveSig(flat, sig)
		if not mg then
			error("Hook: '" .. flat .. "' has no overload (" .. sig .. ")", 2)
		end
		return makeHandle(mg, once, flat)
	end
	h.symbol = mangled
	return h
end

local function ambiguous(flat, n)
	return setmetatable({}, {
		__index = function(_, m)
			if m == "sig" then
				return function(_, sig)
					local mg = N.resolveSig(flat, sig)
					if not mg then
						error("Hook: '" .. flat .. "' has no overload (" .. sig .. ")", 2)
					end
					return makeHandle(mg, false, flat)
				end
			else
				local locs = {}
				for i = 0, n - 1 do
					local loc = N.fnLoc(flat, i)
					if loc == "" then
						loc = N.fnMangled(flat, i) or "?"
					end
					locs[#locs + 1] = loc
				end
				error("Hook: '" .. flat .. "' is ambiguous (" .. n .. " matches: " ..
				table.concat(locs, ", ") .. "); use :sig(args)", 2)
			end
		end,
	})
end

local Hook = {}

function Hook.readCString(value, maxLen: number?): string?
	if type(value) == "string" then
		return value
	end
	if type(value) == "userdata" or type(value) == "lightuserdata" then
		local len = maxLen or 32
		local ok, name = pcall(N.readStr, value, 0, len)
		if ok and type(name) == "string" and name ~= "" then
			return name
		end
	end
	return nil
end

setmetatable(Hook, {
	__index = function(_, flat)
		local n = N.fnCount(flat)
		if n == 0 then
			error("Hook: no such symbol '" .. tostring(flat) .. "' in the augment manifest", 2)
		end
		if n == 1 then
			return makeHandle(N.fnMangled(flat, 0), false, flat)
		end
		return ambiguous(flat, n)
	end,
})

Hook.View = View

return Hook
