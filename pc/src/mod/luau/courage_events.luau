return function(Events, natives)
    local listeners = {}

    local function add(event, fn, once, level)
        if type(event) ~= "string" then
            error("Events: event name must be a string", level)
        end
        if type(fn) ~= "function" then
            error("Events: listener must be a function", level)
        end
        local owner = natives.activeModId()
        if owner == "" then
            error("Events: listeners must be added while the mod loads or from its own callbacks (no active mod, async task callbacks lose the mod context)", level)
        end
        local list = listeners[event]
        if not list then
            list = {}
            listeners[event] = list
        end
        table.insert(list, { fn = fn, once = once, owner = owner, removed = false })
    end

    local function prune(event, predicate)
        local list = listeners[event]
        if not list then
            return
        end
        for i = #list, 1, -1 do
            local entry = list[i]
            if predicate(entry) then
                entry.removed = true
                table.remove(list, i)
            end
        end
        if #list == 0 then
            listeners[event] = nil
        end
    end

    local function on(event, fn)
        add(event, fn, false, 3)
    end

    local function once(event, fn)
        add(event, fn, true, 3)
    end

    local function off(event, fn)
        prune(event, function(entry)
            return entry.fn == fn
        end)
    end

    local function fire(event, data)
        local list = listeners[event]
        if not list then
            return
        end
        local snapshot = table.clone(list)
        for _, entry in ipairs(snapshot) do
            if not entry.removed then
                if entry.once then
                    prune(event, function(other)
                        return other == entry
                    end)
                end
                natives.callAs(entry.owner, entry.fn, data, event)
            end
        end
    end

    local function release(owner)
        local events = {}
        for event in pairs(listeners) do
            table.insert(events, event)
        end
        for _, event in ipairs(events) do
            prune(event, function(entry)
                return entry.owner == owner
            end)
        end
    end

    Events.on = on
    Events.once = once
    Events.off = off
    Events.fire = fire

    return { fire = fire, release = release }
end
