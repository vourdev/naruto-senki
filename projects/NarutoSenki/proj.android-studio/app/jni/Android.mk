LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE := cocos2dcpp_shared

LOCAL_MODULE_FILENAME := libcocos2dcpp

COCOS_ROOT := $(LOCAL_PATH)/../../../../../

LOCAL_SRC_FILES := narutosenki/main.cpp \
	    ../../../Classes/AppDelegate.cpp \
		../../../Classes/ActionButton.cpp \
		../../../Classes/CharacterBase.cpp \
		../../../Classes/BGLayer.cpp \
		../../../Classes/CreditsLayer.cpp \
		../../../Classes/Effect.cpp \
		../../../Classes/Element.cpp \
		../../../Classes/GameLayer.cpp \
		../../../Classes/GameOver.cpp \
		../../../Classes/GameScene.cpp \
		../../../Classes/GearLayer.cpp \
		../../../Classes/HPBar.cpp \
		../../../Classes/HudLayer.cpp \
		../../../Classes/JoyStick.cpp \
		../../../Classes/LoadLayer.cpp \
		../../../Classes/PauseLayer.cpp \
		../../../Classes/SelectLayer.cpp \
		../../../Classes/StartMenu.cpp \
		../../../Classes/MyUtils/CCScrewLayer.cpp \
		../../../Classes/MyUtils/CCShake.cpp \
		../../../Classes/MyUtils/CCStrokeLabel.cpp \
		../../../Classes/MyUtils/KTools.cpp \
		../../../Classes/MyUtils/MD5ChecksumDefines.cpp \
		../../../Classes/UI/GameModeLayer.cpp \
		../../../Classes/UI/HasSlainTemplate.cpp \
		../../../Classes/UI/OugisCutInTemplate.cpp \
		../../../Classes/UI/TrainingInspectorLayer.cpp \
		../../../Classes/Online/Core/Log.cpp \
		../../../Classes/Online/Battle/RemoteController.cpp \
		../../../Classes/Online/Battle/SnapshotAssembler.cpp \
		../../../Classes/Online/Battle/UnitMirror.cpp \
		../../../Classes/Online/Proto/Wire.cpp \
		../../../Classes/Online/Proto/Messages.cpp \
		../../../Classes/Online/Net/UdpSocket.cpp \
		../../../Classes/Online/Net/ReliableChannel.cpp \
		../../../Classes/Online/Session/RoomCode.cpp \
		../../../Classes/Online/Session/Discovery.cpp \
		../../../Classes/Online/Session/Lobby.cpp \
		../../../Classes/Online/Session/HostSession.cpp \
		../../../Classes/Online/Session/ClientSession.cpp \
		../../../Classes/Online/OnlineService.cpp \
		../../../Classes/Online/OnlineBindings.cpp \
		../../../Classes/Online/Platform/WifiHostBridge.cpp \
		../../../Classes/Utils/QrCode.cpp \
		../../../Classes/Utils/QrCodePng.cpp \
        ../../../../../external/sqlite3/src/sqlite3.c \

LOCAL_C_INCLUDES := $(LOCAL_PATH)/../../../Classes \
					$(LOCAL_PATH)/../../../Classes/Core \
					$(COCOS_ROOT)/external \
					$(COCOS_ROOT)/external/sqlite3/src \

LOCAL_WHOLE_STATIC_LIBRARIES += cocos2dx_static
LOCAL_WHOLE_STATIC_LIBRARIES += cocosdenshion_static
LOCAL_WHOLE_STATIC_LIBRARIES += cocos_lua_static
LOCAL_WHOLE_STATIC_LIBRARIES += cocos_extension_static

include $(BUILD_SHARED_LIBRARY)

$(call import-module,cocos2dx)
$(call import-module,CocosDenshion/android)
$(call import-module,extensions)
$(call import-module,scripting/lua/proj.android)
