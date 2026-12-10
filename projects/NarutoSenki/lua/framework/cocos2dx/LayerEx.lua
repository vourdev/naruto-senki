
local c = cc
local Layer = c.Layer

local nativeRegisterScriptKeypadHandler = Layer.registerScriptKeypadHandler
Layer._nativeRegisterScriptKeypadHandler = nativeRegisterScriptKeypadHandler

function Layer:addKeypadEventListener(listener)
    if nativeRegisterScriptKeypadHandler then
        nativeRegisterScriptKeypadHandler(self, function(eventName)
            local key = (eventName == "backClicked" and "back")
                or (eventName == "menuClicked" and "menu")
                or eventName
            listener(key)
        end)
        return
    end
    PRINT_DEPRECATED("Layer.addKeypadEventListener() is deprecated, please use Layer.registerScriptHandler()")
    self:registerScriptHandler(c.KEYPAD_EVENT, function(event)
        listener(event.key)
    end)
end

function Layer:registerScriptKeypadHandler(listener)
    if nativeRegisterScriptKeypadHandler then
        nativeRegisterScriptKeypadHandler(self, function(eventName)
            local key = (eventName == "backClicked" and "back")
                or (eventName == "menuClicked" and "menu")
                or eventName
            listener(key)
        end)
        return
    end
    PRINT_DEPRECATED("Layer.registerScriptKeypadHandler() is deprecated, please use Layer.registerScriptHandler()")
    self:registerScriptHandler(c.KEYPAD_EVENT, function(event)
        listener(event.key)
    end)
end

function Layer:addAccelerateEventListener(listener)
    PRINT_DEPRECATED("Layer.addAccelerateEventListener() is deprecated, please use Layer.registerScriptHandler()")
    self:registerScriptHandler(c.ACCELERATE_EVENT, function(event)
        listener(event.x, event.y, event.z, event.timestamp)
    end)
end

function Layer:registerScriptAccelerateHandler(listener)
    PRINT_DEPRECATED("Layer.registerScriptAccelerateHandler() is deprecated, please use Layer.registerScriptHandler()")
    self:registerScriptHandler(c.ACCELERATE_EVENT, function(event)
        listener(event.x, event.y, event.z, event.timestamp)
    end)
end
