package com.kenshin.narutosenki;

import android.content.Context;
import android.net.wifi.WifiManager;
import android.os.Bundle;
import android.view.KeyEvent;
import android.view.View;
import android.view.WindowManager;

import org.cocos2dx.lib.Cocos2dxActivity;
import org.cocos2dx.lib.Cocos2dxGLSurfaceView;

public class NarutoSenki extends Cocos2dxActivity{
	// Online Battle: Android drops broadcast/multicast UDP unless a MulticastLock is held.
	// Called from C++ (OnlineService) while a room is open or being searched.
	private static WifiManager.MulticastLock sMulticastLock;
	private static WifiManager.WifiLock sWifiLock;

	// Online Battle: DHCP gateway of the joined Wi-Fi (the hotspot phone when joining a hotspot;
	// Android 11+ hotspots do not use x.x.x.1). 0 when unknown.
	public static int getWifiGateway() {
		try {
			WifiManager wifi = (WifiManager) getContext().getApplicationContext().getSystemService(Context.WIFI_SERVICE);
			if (wifi == null || wifi.getDhcpInfo() == null) return 0;
			return wifi.getDhcpInfo().gateway;
		} catch (Exception e) {
			return 0;
		}
	}

	// Online Battle: pin the process to the Wi-Fi interface while a session runs. A phone on a
	// hotspot without internet may otherwise keep sending UDP over mobile data, so discovery
	// (and even the manual host IP) would never reach the host.
	public static void bindWifiNetwork(boolean on) {
		if (android.os.Build.VERSION.SDK_INT < 23) return;
		try {
			android.net.ConnectivityManager cm = (android.net.ConnectivityManager)
					getContext().getApplicationContext().getSystemService(Context.CONNECTIVITY_SERVICE);
			if (cm == null) return;
			if (!on) {
				cm.bindProcessToNetwork(null);
				return;
			}
			android.net.Network wifi = null;
			for (android.net.Network n : cm.getAllNetworks()) {
				android.net.NetworkCapabilities caps = cm.getNetworkCapabilities(n);
				if (caps != null && caps.hasTransport(android.net.NetworkCapabilities.TRANSPORT_WIFI)) {
					wifi = n;
					break;
				}
			}
			cm.bindProcessToNetwork(wifi);
		} catch (Exception e) {
			android.util.Log.w("NARSEN_NET", "bind wifi: " + e);
		}
	}

	public static void setMulticastLock(boolean on) {
		try {
			if (on) {
				if (sMulticastLock == null) {
					WifiManager wifi = (WifiManager) getContext().getApplicationContext().getSystemService(Context.WIFI_SERVICE);
					if (wifi == null) return;
					sMulticastLock = wifi.createMulticastLock("narsen_online");
					sMulticastLock.setReferenceCounted(false);
				}
				sMulticastLock.acquire();
			} else if (sMulticastLock != null && sMulticastLock.isHeld()) {
				sMulticastLock.release();
			}
		} catch (Exception e) {
			android.util.Log.w("NARSEN_NET", "multicast lock: " + e);
		}
		setWifiLowLatency(on);
	}

	// While Online is open keep the Wi-Fi radio out of power save: a dozing client batches the
	// hotspot's packets every 100-300 ms, which shows up as stutter and timeouts for joiners.
	private static void setWifiLowLatency(boolean on) {
		try {
			if (on) {
				if (sWifiLock == null) {
					WifiManager wifi = (WifiManager) getContext().getApplicationContext().getSystemService(Context.WIFI_SERVICE);
					if (wifi == null) return;
					int mode = android.os.Build.VERSION.SDK_INT >= 29
						? WifiManager.WIFI_MODE_FULL_LOW_LATENCY
						: WifiManager.WIFI_MODE_FULL_HIGH_PERF;
					sWifiLock = wifi.createWifiLock(mode, "narsen_online");
					sWifiLock.setReferenceCounted(false);
				}
				sWifiLock.acquire();
			} else if (sWifiLock != null && sWifiLock.isHeld()) {
				sWifiLock.release();
			}
		} catch (Exception e) {
			android.util.Log.w("NARSEN_NET", "wifi lock: " + e);
		}
	}

	protected void onCreate(Bundle savedInstanceState){
		// Fullscreen edge to edge: draw under the camera cutout too (no black bar on its side)
		if (android.os.Build.VERSION.SDK_INT >= 28) {
			WindowManager.LayoutParams lp = getWindow().getAttributes();
			lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
			getWindow().setAttributes(lp);
		}
		super.onCreate(savedInstanceState);
		getWindow().setFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON, WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
		hideSystemBars();
	}

	@Override
	public void onWindowFocusChanged(boolean hasFocus) {
		super.onWindowFocusChanged(hasFocus);
		if (hasFocus) {
			hideSystemBars();
		}
	}

	// Full-screen game: with 3-button navigation the bar otherwise stays on top of the
	// right edge of the HUD (attack / skill buttons). Swiping from the edge shows it briefly.
	private void hideSystemBars() {
		getWindow().getDecorView().setSystemUiVisibility(
				View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
				| View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
				| View.SYSTEM_UI_FLAG_FULLSCREEN
				| View.SYSTEM_UI_FLAG_LAYOUT_STABLE
				| View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
				| View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN);
	}

	// Wi-Fi Battle: LocalOnlyHotspot needs ACCESS_FINE_LOCATION at runtime on Android 8-12.
	@Override
	public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grantResults) {
		super.onRequestPermissionsResult(requestCode, permissions, grantResults);
		WifiHostBridge.onRequestPermissionsResult(requestCode);
	}

	public Cocos2dxGLSurfaceView onCreateGLSurfaceView() {
		return new LuaGLSurfaceView(this);
	}

     static {
         System.loadLibrary("cocos2dcpp");
     }
}

class LuaGLSurfaceView extends Cocos2dxGLSurfaceView{

	public LuaGLSurfaceView(Context context){
		super(context);
	}

	public boolean onKeyDown(int keyCode, KeyEvent event) {
		return super.onKeyDown(keyCode, event);
	}
}
