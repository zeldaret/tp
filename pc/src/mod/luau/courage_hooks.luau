local Hook = require("Augment.Hook")
local Mixin = require("Augment.Mixin")
local N = require("Augment.Native")
local Actors = require("Courage.Actors")

local Hooks = {}

local PHASE_CREATE_DONE = 2

local function stageCString(name)
	if type(name) == "string" then
		return Mixin.cstr(name)
	end
	return name
end

local DEFAULT_ITEM_SYMBOLS = {
	"fopAcM_createItem",
	"fopAcM_createItemForPresentDemo",
	"fopAcM_createItemForDirectGet",
	"fopAcM_createItemForSimpleDemo",
	"fopAcM_createItemForTrBoxDemo",
	"fopAcM_createItemFromTable",
}

function Hooks.readStageName(stageArg): string?
	return Hook.readCString(stageArg, 16)
end

function Hooks.trackStageName(mod, opts)
	opts = opts or {}
	local current = opts.default or "*"

	mod:after("daAlink_c_checkStageName", function(ctx)
		local ret = ctx.ret
		if not ret or ret == 0 then
			return
		end
		local name = Hooks.readStageName(ctx.i_stageName)
		if name and name ~= "" and name ~= current then
			current = name
			if opts.onChange then
				opts.onChange(name)
			end
		end
	end)

	return {
		get = function()
			return current
		end,
		set = function(name)
			if name and name ~= "" then
				current = name
			end
		end,
		reset = function()
			current = opts.default or "*"
		end,
	}
end

local ITEM_FIELD_BY_SYMBOL = {
	fopAcM_createItemFromTable = "i_tableNo",
}

function Hooks.overrideItemGrant(mod, remapFn, opts)
	opts = opts or {}
	local symbols = opts.symbols or DEFAULT_ITEM_SYMBOLS

	for _, symbol in ipairs(symbols) do
		local fieldName = opts.fieldName or ITEM_FIELD_BY_SYMBOL[symbol] or "i_itemNo"
		mod:before(symbol, function(ctx)
			local ok, current = pcall(function()
				return ctx[fieldName]
			end)
			if not ok then
				current = nil
			end
			local replacement = remapFn(current, ctx)
			if replacement == false then
				ctx.cancelled = true
			elseif replacement ~= nil and current ~= nil then
				ctx[fieldName] = replacement
			end
		end)
	end
end

function Hooks.remapSetNextStage(mod, opts)
	opts = opts or {}
	local skipStages = opts.skipStages or { ["F_SP108"] = true }
	local symbol = opts.symbol or "dComIfGp_setNextStage"
	local lookup = opts.lookup
	if type(lookup) ~= "function" then
		error("Courage.Hooks.remapSetNextStage requires opts.lookup", 2)
	end

	local SET_NEXT_STAGE_SHORT = "ptr,i16,i8,i8"
	local SET_NEXT_STAGE_FULL = "ptr,i16,i8,i8,f32,u32,i32,i8,i16,i32,i32"

	local function applyCore(ctx)
		local stageName = Hooks.readStageName(ctx.i_stage)
		if not stageName or skipStages[stageName] then
			return
		end

		local point = ctx.i_point
		local roomNo = ctx.i_roomNo
		local layer = ctx.i_layer
		if type(point) ~= "number" or type(roomNo) ~= "number" or type(layer) ~= "number" then
			return
		end

		local dest = lookup(stageName, point, roomNo, layer)
		if not dest then
			return
		end

		if opts.onRemap then
			opts.onRemap(ctx, dest)
		end

		if dest.stageName then
			ctx.i_stage = stageCString(dest.stageName)
		end
		if dest.point ~= nil then
			ctx.i_point = dest.point
		end
		if dest.room ~= nil then
			ctx.i_roomNo = dest.room
		end
		if dest.layer ~= nil then
			ctx.i_layer = dest.layer
		end
	end

	local function clearOoccooIfNeeded()
		if not opts.clearOoccooMode then
			return
		end
		local ok, lastMode = pcall(Mixin.arg, 5, "u32")
		if ok and type(lastMode) == "number" and lastMode == 0xC then
			pcall(Mixin.setArg, 5, "u32", 0)
		end
	end

	local function applyFull(ctx)
		applyCore(ctx)
		clearOoccooIfNeeded()
	end

	if opts.clearOoccooMode then
		Hook[symbol]:sig(SET_NEXT_STAGE_FULL):before(applyFull)
	else
		Hook[symbol]:sig(SET_NEXT_STAGE_SHORT):before(applyCore)
	end
end

function Hooks.procId(name)
	if type(name) ~= "number" and type(name) ~= "string" then
		return nil
	end
	return Actors.proc_id(name)
end

function Hooks.procName(id)
	if type(id) ~= "number" then
		return nil
	end
	local name = Actors.proc_name(id)
	if name == nil then
		return nil
	end
	return "PROC_" .. name
end

local function procSet(list)
	if list == nil then
		return nil
	end
	if type(list) ~= "table" then
		error("Courage.Hooks: opts.procs must be a table of process names or ids", 3)
	end
	local set = {}
	local function add(value)
		local id = Hooks.procId(value)
		if id == nil then
			error("Courage.Hooks: unknown process '" .. tostring(value) .. "' in opts.procs", 4)
		end
		set[id] = true
	end
	for k, v in pairs(list) do
		if type(k) == "number" and (type(v) == "string" or type(v) == "number") then
			add(v)
		elseif v then
			add(k)
		end
	end
	return set
end

function Hooks.wrap(structName, ptr)
	if ptr == nil then
		return nil
	end
	return Hook.View(structName, ptr)
end

function Hooks.actorView(ptr)
	return Hooks.wrap("fopAc_ac_c", ptr)
end

function Hooks.actorProc(ptr)
	if ptr == nil then
		return nil
	end
	local ok, prof = pcall(Actors.proc_of, ptr)
	if ok and type(prof) == "number" then
		return prof
	end
	return nil
end

function Hooks.onActorCreate(mod, fn, opts)
	opts = opts or {}
	local procs = procSet(opts.procs)
	mod:after("fpcBs_SubCreate", function(ctx)
		if ctx.ret ~= PHASE_CREATE_DONE then
			return
		end
		local ptr = Mixin.arg(0, "ptr")
		if not ptr then
			return
		end
		local prof = Hooks.actorProc(ptr)
		if procs and not (prof and procs[prof]) then
			return
		end
		fn(ptr, prof)
	end)
end

function Hooks.onActorDelete(mod, fn, opts)
	opts = opts or {}
	local procs = procSet(opts.procs)
	local capture = opts.capture
	local pendingPtr, pendingProf, pendingData
	mod:before("fpcBs_Delete", function(ctx)
		pendingPtr = Mixin.arg(0, "ptr")
		pendingProf = Hooks.actorProc(pendingPtr)
		pendingData = nil
		if capture and pendingPtr and (not procs or (pendingProf and procs[pendingProf])) then
			pendingData = capture(Hooks.actorView(pendingPtr), pendingProf)
		end
	end)
	mod:after("fpcBs_Delete", function(ctx)
		local ptr, prof, data = pendingPtr, pendingProf, pendingData
		pendingPtr, pendingProf, pendingData = nil, nil, nil
		if not ptr or ctx.ret ~= 1 then
			return
		end
		if procs and not (prof and procs[prof]) then
			return
		end
		fn(ptr, prof, data)
	end)
end

local atInfoFields
local function atInfoRead(infoPtr, name, kind)
	if not infoPtr then
		return nil
	end
	if atInfoFields == nil then
		atInfoFields = false
		local ok, flds = pcall(N.fields, "dCcU_AtInfo")
		if ok and type(flds) == "table" and next(flds) ~= nil then
			atInfoFields = {}
			for _, f in ipairs(flds) do
				atInfoFields[f.name] = f
			end
		end
	end
	if atInfoFields == false then
		return nil
	end
	local f = atInfoFields[name]
	if not f then
		return nil
	end
	local ok, v = pcall(Mixin.read, infoPtr, f.offset, kind or f.kind)
	if ok then
		return v
	end
	return nil
end

function Hooks.onEnemyDamaged(mod, fn, opts)
	opts = opts or {}
	local procs = procSet(opts.procs)
	mod:after("cc_at_check", function(ctx)
		local infoPtr = Mixin.arg(1, "ptr")
		if not infoPtr then
			return
		end
		local power = atInfoRead(infoPtr, "mAttackPower")
		if type(power) ~= "number" or power == 0 then
			return
		end
		local enemyPtr = Mixin.arg(0, "ptr")
		local prof = Hooks.actorProc(enemyPtr)
		if procs and not (prof and procs[prof]) then
			return
		end
		local attackerPtr = atInfoRead(infoPtr, "mpActor", "ptr")
		fn({
			enemy = Hooks.actorView(enemyPtr),
			enemyPtr = enemyPtr,
			proc = prof,
			attacker = attackerPtr and Hooks.actorView(attackerPtr) or nil,
			attackerPtr = attackerPtr,
			attackerProc = Hooks.actorProc(attackerPtr),
			damage = power,
			killed = atInfoRead(infoPtr, "mHitStatus") == 2,
		})
	end)
end

function Hooks.onEnemyKilled(mod, fn, opts)
	local seen = {}
	mod:after("fpcBs_Delete", function(ctx)
		if ctx.ret == 1 then
			local ptr = Mixin.arg(0, "ptr")
			if ptr then
				seen[ptr] = nil
			end
		end
	end)
	Hooks.onEnemyDamaged(mod, function(hit)
		if not hit.killed or seen[hit.enemyPtr] then
			return
		end
		seen[hit.enemyPtr] = true
		fn(hit)
	end, opts)
end

function Hooks.onPlayerDamaged(mod, fn)
	mod:before("daAlink_c_setDamagePoint", function(ctx)
		local amount = ctx.i_dmgAmount
		if type(amount) ~= "number" then
			return
		end
		local result = fn(amount, ctx)
		if result == false then
			ctx.cancelled = true
		elseif type(result) == "number" and result ~= amount then
			ctx.i_dmgAmount = result
		end
	end)
end

function Hooks.saveSlotStorage()
	local Storage = require("Petrichor.Storage")
	local Save = require("Courage.Save")
	local function slot()
		if Save.has_active_save() then
			return Save.file_no()
		end
		return 0
	end
	local function prefix()
		return "slot" .. tostring(slot()) .. ":"
	end
	return {
		slot = slot,
		store = function(k, v)
			Storage.store(prefix() .. k, v)
		end,
		retrieve = function(k)
			return Storage.retrieve(prefix() .. k)
		end,
		default = function(k, v)
			local cur = Storage.retrieve(prefix() .. k)
			if cur == nil then
				Storage.store(prefix() .. k, v)
				return v
			end
			return cur
		end,
		clear = function(k)
			Storage.clear(prefix() .. k)
		end,
		save = function()
			Storage.save()
		end,
	}
end

function Hooks.trackSaveFile(mod, opts)
	opts = opts or {}
	local Timer = require("Courage.Timer")
	local Save = require("Courage.Save")
	local current = -1
	local handle = Timer.every(opts.interval or 0.5, function()
		local n = -1
		if Save.has_active_save() then
			n = Save.file_no()
		end
		if n ~= current then
			local prev = current
			current = n
			if opts.onChange then
				opts.onChange(n, prev)
			end
		end
	end)
	return {
		get = function()
			return current
		end,
		cancel = function()
			handle:cancel()
		end,
	}
end

return Hooks
