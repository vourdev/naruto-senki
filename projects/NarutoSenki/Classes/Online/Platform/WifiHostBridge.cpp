#include "Online/Platform/WifiHostBridge.h"

#include "Online/Core/Log.h"
#include "Utils/QrCode.h"

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
#include "cocos2d.h"
#include "platform/android/jni/JniHelper.h"
#endif

namespace online
{
namespace wifi
{
namespace
{
const char *kJavaClass = "com/kenshin/narutosenki/WifiHostBridge";

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
std::string callString(const char *method)
{
	cocos2d::JniMethodInfo t;
	std::string out;
	if (!cocos2d::JniHelper::getStaticMethodInfo(t, kJavaClass, method, "()Ljava/lang/String;"))
		return out;
	jstring js = static_cast<jstring>(t.env->CallStaticObjectMethod(t.classID, t.methodID));
	if (js)
	{
		out = cocos2d::JniHelper::jstring2string(js);
		t.env->DeleteLocalRef(js);
	}
	t.env->DeleteLocalRef(t.classID);
	return out;
}
#endif

std::string field(const std::string &packed, int index)
{
	int i = 0;
	size_t start = 0;
	while (i < index)
	{
		const size_t bar = packed.find('|', start);
		if (bar == std::string::npos)
			return std::string();
		start = bar + 1;
		++i;
	}
	const size_t end = packed.find('|', start);
	return packed.substr(start, end == std::string::npos ? std::string::npos : end - start);
}
} // namespace

std::string startHotspot()
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
	callString("startHotspot"); // returns its info snapshot, which we ignore
	return hotspotInfo();
#else
	return std::string();
#endif
}

std::string stopHotspot()
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
	callString("stopHotspot");
	return hotspotInfo();
#else
	return std::string();
#endif
}

std::string hotspotInfo()
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
	const std::string s = callString("hotspotInfo");
	if (!s.empty())
		return s;
#endif
	return "||||";
}

std::string networkInfo()
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
	const std::string s = callString("networkInfo");
	if (!s.empty())
		return s;
#endif
	return "||0|";
}

bool requestPermissions()
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
	cocos2d::JniMethodInfo t;
	if (!cocos2d::JniHelper::getStaticMethodInfo(t, kJavaClass, "requestPermissions", "()Z"))
		return false;
	const bool granted = t.env->CallStaticBooleanMethod(t.classID, t.methodID) == JNI_TRUE;
	t.env->DeleteLocalRef(t.classID);
	return granted;
#else
	return false;
#endif
}

std::string permissionState()
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
	return callString("permissionState");
#else
	return "unsupported";
#endif
}

std::string writeHotspotQr(const char *fileName)
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
	const std::string packed = hotspotInfo();
	const std::string ssid = field(packed, 0);
	const std::string pass = field(packed, 1);
	const std::string state = field(packed, 3);
	if (ssid.empty() || state != "ready")
		return std::string();

	const std::string path = cocos2d::CCFileUtils::sharedFileUtils()->getWritablePath() +
							 (fileName ? fileName : "narsen_hotspot_qr.png");
	if (!qr::writePng(qr::wifiPayload(ssid, pass), path))
	{
		log("qr write failed: %s", path.c_str());
		return std::string();
	}
	return path;
#else
	(void)fileName;
	return std::string();
#endif
}
} // namespace wifi
} // namespace online
