return function(natives)
    local Timer = require("Petrichor.Timer")
    local FrameTimer = require("Courage.FrameTimer")

    local CourageTimer = {}

    CourageTimer.Handle = Timer.Handle

    local FrameHandle = {}
    FrameHandle.__index = FrameHandle

    function FrameHandle:cancel()
        if self.cancelled then
            return true
        end
        if FrameTimer.cancel(self.id) then
            self.cancelled = true
            return true
        end
        return false
    end

    function FrameHandle:is_cancelled()
        return self.cancelled == true
    end

    function FrameHandle:is_active()
        return not self.cancelled and FrameTimer.active(self.id)
    end

    CourageTimer.FrameHandle = FrameHandle

    local function checkCallback(fn)
        if type(fn) ~= "function" then
            error("Courage.Timer: callback must be a function", 3)
        end
    end

    function CourageTimer.after(seconds, fn)
        checkCallback(fn)
        return Timer.after(seconds, natives.bind(fn))
    end

    function CourageTimer.every(seconds, fn)
        checkCallback(fn)
        return Timer.every(seconds, natives.bind(fn))
    end

    function CourageTimer.after_then_every(seconds, interval, fn)
        checkCallback(fn)
        return Timer.after_then_every(seconds, interval, natives.bind(fn))
    end

    local function newHandle()
        return setmetatable({ id = 0, cancelled = false }, FrameHandle)
    end

    function CourageTimer.after_frames(frames, fn)
        checkCallback(fn)
        local h = newHandle()
        h.id = FrameTimer.after(frames, function()
            fn(h)
        end)
        return h
    end

    function CourageTimer.every_frames(frames, fn)
        checkCallback(fn)
        local h = newHandle()
        h.id = FrameTimer.every(frames, function()
            fn(h)
        end)
        return h
    end

    function CourageTimer.after_frames_then_every(delay, interval, fn)
        checkCallback(fn)
        local h = newHandle()
        h.id = FrameTimer.after_then_every(delay, interval, function()
            fn(h)
        end)
        return h
    end

    return CourageTimer
end
