--
-- Hook for GameLayer
--
hook = {}

function hook.registerHandle(target, handler)
    target:registerScriptHandler(function(event)
        -- invoke handler
        handler(target)
    end)
end

function hook.registerInitHandlerOnly(target)
    if not target.init then
        log('Not found function target:init()')
        return
    end

    -- The node fires this handler on every lifecycle event (enter, enterTransitionFinish, ...).
    -- Unregister before running init: if init raised after building part of the screen, the next
    -- event would run it again and draw a second copy of the UI on top of the first.
    target:registerScriptHandler(function(event)
        target:unregisterScriptHandler()
        local ok, err = xpcall(function() target:init() end, debug.traceback)
        if not ok then
            log('[NARSEN_ERR] init failed: %s', tostring(err))
        end
    end)
end
