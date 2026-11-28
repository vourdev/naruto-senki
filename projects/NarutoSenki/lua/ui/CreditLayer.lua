--
-- CreditLayer
--
function CreditsLayer_BackToStartMenu()
    audio.stopMusic(true)
    nswos.playUiSfx('cancel')
    local menuScene = CCScene:create()
    local menuLayer = StartMenu:create()

    hook.registerInitHandlerOnly(menuLayer)
    menuScene:addChild(menuLayer)
    director.replaceSceneWithFade(menuScene, 1)
end
