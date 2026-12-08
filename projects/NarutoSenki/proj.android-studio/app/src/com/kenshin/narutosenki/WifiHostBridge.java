package com.kenshin.narutosenki;

import android.Manifest;
import android.app.Activity;
import android.content.Context;
import android.content.pm.PackageManager;
import android.location.LocationManager;
import android.net.DhcpInfo;
import android.net.wifi.WifiConfiguration;
import android.net.wifi.WifiInfo;
import android.net.wifi.WifiManager;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;

import org.cocos2dx.lib.Cocos2dxActivity;

import java.util.Locale;

/**
 * Wi-Fi Battle host helper.
 *
 * <p>Mode A ("same Wi-Fi"): only reports the joined SSID / band so the lobby can warn about
 * 2.4 GHz. Mode B ("hotspot + QR"): starts an Android LocalOnlyHotspot (API 26+) whose
 * SSID/passphrase go into a standard {@code WIFI:} QR payload, so joiners connect with the
 * phone camera and never need the in-game CAMERA permission.
 *
 * <p>All API 26+ types live in nested classes: the app still runs on API 21 devices.
 */
public final class WifiHostBridge {
    private static final String TAG = "NARSEN_NET";
    private static final int PERMISSION_REQUEST = 4701;

    private static final Handler sHandler = new Handler(Looper.getMainLooper());

    // Hotspot callbacks run on the UI thread while C++ polls from the GL thread: volatile
    // fields plus sLock keep the polled snapshot coherent, and sCancelRequested lets
    // stopHotspot() cancel a start that has not called back yet.
    private static final Object sLock = new Object();
    private static volatile String sState = "idle"; // idle|starting|ready|failed|denied
    private static volatile String sSsid = "";
    private static volatile String sPass = "";
    private static volatile String sBand = "";
    private static volatile String sError = "";
    private static Object sReservation; // WifiManager.LocalOnlyHotspotReservation (API 26+)
    private static boolean sCancelRequested;

    private WifiHostBridge() {}

    private static Activity activity() {
        Context ctx = Cocos2dxActivity.getContext();
        return ctx instanceof Activity ? (Activity) ctx : null;
    }

    private static WifiManager wifi(Context ctx) {
        if (ctx == null) return null;
        return (WifiManager) ctx.getApplicationContext().getSystemService(Context.WIFI_SERVICE);
    }

    private static String fail(String reason) {
        synchronized (sLock) {
            sState = "failed";
            sError = reason;
        }
        Log.w(TAG, "hotspot failed: " + reason);
        return info();
    }

    // --- called from C++ (Online/Platform/WifiHostBridge.cpp) ---------------------------

    public static String startHotspot() {
        final Activity act = activity();
        if (act == null) return fail("no_activity");
        if (Build.VERSION.SDK_INT < 26) return fail("unsupported");
        synchronized (sLock) {
            if (sReservation != null) {
                sState = "ready";
                return info();
            }
        }
        if (!hasLocationPermission(act)) {
            synchronized (sLock) {
                sState = "denied";
                sError = "permission";
            }
            return info();
        }
        if (!locationEnabled(act)) return fail("location");

        synchronized (sLock) {
            // Starting takes a moment; STOP or leaving the lobby meanwhile sets this flag so a
            // late onStarted() closes the hotspot again instead of leaking it.
            sCancelRequested = false;
            sState = "starting";
            sError = "";
            // The public LocalOnlyHotspot cannot choose SSID/passphrase or band, so the system
            // picks the band; Api30Read reports it when the OS exposes it. Mode A (router
            // 5 GHz) remains the reliable 5 GHz path.
            sBand = "auto";
        }
        // WifiManager + runtime permission dialogs must run on the UI thread; C++ calls this
        // from the GL thread.
        act.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                try {
                    Api26.start(act);
                } catch (Throwable t) {
                    fail("start:" + t.getClass().getSimpleName());
                }
            }
        });
        return info();
    }

    public static String stopHotspot() {
        Object reservation;
        synchronized (sLock) {
            sCancelRequested = true; // also cancels a start that has not called back yet
            reservation = sReservation;
            sReservation = null;
            sState = "idle";
            sSsid = "";
            sPass = "";
            sBand = "";
            sError = "";
        }
        if (reservation instanceof WifiManager.LocalOnlyHotspotReservation) {
            try {
                ((WifiManager.LocalOnlyHotspotReservation) reservation).close();
            } catch (Throwable t) {
                Log.w(TAG, "hotspot stop: " + t);
            }
        }
        return info();
    }

    /** "ssid|pass|band|state|error"; fields never contain '|'. */
    public static String hotspotInfo() {
        return info();
    }

    /** "ssid|freqMhz|is5g|ip" for the Wi-Fi currently joined (Mode A). */
    public static String networkInfo() {
        try {
            WifiManager m = wifi(activity());
            if (m == null) return "||0|";
            WifiInfo info = m.getConnectionInfo();
            if (info == null) return "||0|";

            String ssid = "";
            try {
                ssid = info.getSSID();
            } catch (Throwable ignored) {
                // API 27+ needs location permission for the SSID; the band still works.
            }
            if (ssid == null || ssid.contains("unknown")) ssid = "";
            if (ssid.length() >= 2 && ssid.startsWith("\"") && ssid.endsWith("\"")) {
                ssid = ssid.substring(1, ssid.length() - 1);
            }
            if (ssid.indexOf('|') >= 0) ssid = ssid.replace('|', ' ');

            int freq = 0;
            try {
                freq = info.getFrequency();
            } catch (Throwable ignored) {
            }
            boolean is5 = freq >= 4900 && freq <= 5900;
            String ip = "";
            DhcpInfo dhcp = m.getDhcpInfo();
            if (dhcp != null) ip = ipv4(dhcp.ipAddress);
            return ssid + "|" + freq + "|" + (is5 ? 1 : 0) + "|" + ip;
        } catch (Throwable t) {
            return "||0|";
        }
    }

    public static boolean requestPermissions() {
        final Activity act = activity();
        if (act == null) return false;
        if (Build.VERSION.SDK_INT < 23) return true;
        if (hasLocationPermission(act)) return true;
        act.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                act.requestPermissions(new String[]{Manifest.permission.ACCESS_FINE_LOCATION}, PERMISSION_REQUEST);
            }
        });
        return false;
    }

    public static String permissionState() {
        final Activity act = activity();
        if (act == null) return "missing";
        return hasLocationPermission(act) ? "granted" : "missing";
    }

    public static void onRequestPermissionsResult(int requestCode) {
        if (requestCode != PERMISSION_REQUEST) return;
        final Activity act = activity();
        if (act != null && hasLocationPermission(act)) {
            Log.i(TAG, "location permission granted");
        } else {
            synchronized (sLock) {
                sState = "denied";
                sError = "permission";
            }
            Log.w(TAG, "location permission denied");
        }
    }

    // --- helpers -----------------------------------------------------------------------

    private static String info() {
        return sSsid + "|" + sPass + "|" + sBand + "|" + sState + "|" + sError;
    }

    private static boolean hasLocationPermission(Context ctx) {
        if (Build.VERSION.SDK_INT < 23) return true;
        return ctx.checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION)
                == PackageManager.PERMISSION_GRANTED;
    }

    private static boolean locationEnabled(Context ctx) {
        try {
            LocationManager lm = (LocationManager) ctx.getSystemService(Context.LOCATION_SERVICE);
            if (lm == null) return true;
            if (Build.VERSION.SDK_INT >= 28) {
                return lm.isLocationEnabled();
            }
            return lm.isProviderEnabled(LocationManager.GPS_PROVIDER)
                    || lm.isProviderEnabled(LocationManager.NETWORK_PROVIDER);
        } catch (Throwable t) {
            return true;
        }
    }

    private static String ipv4(int littleEndian) {
        return String.format(Locale.US, "%d.%d.%d.%d",
                littleEndian & 0xFF, (littleEndian >> 8) & 0xFF,
                (littleEndian >> 16) & 0xFF, (littleEndian >> 24) & 0xFF);
    }

    // --- API 26: default LocalOnlyHotspot ----------------------------------------------

    private static final class Api26 {
        static void start(Activity act) throws Exception {
            WifiManager m = wifi(act);
            if (m == null) throw new IllegalStateException("no_wifi");
            m.startLocalOnlyHotspot(new Callback(), sHandler);
        }

        static void read(Object reservation) {
            try {
                if (Build.VERSION.SDK_INT >= 30) {
                    Api30Read.read(reservation);
                    return;
                }
                WifiConfiguration c =
                        ((WifiManager.LocalOnlyHotspotReservation) reservation).getWifiConfiguration();
                if (c == null) return;
                sSsid = c.SSID == null ? "" : c.SSID;
                sPass = c.preSharedKey == null ? "" : c.preSharedKey;
            } catch (Throwable t) {
                Log.w(TAG, "hotspot config: " + t);
            }
        }

        static final class Callback extends WifiManager.LocalOnlyHotspotCallback {
            @Override
            public void onStarted(WifiManager.LocalOnlyHotspotReservation reservation) {
                synchronized (sLock) {
                    if (sCancelRequested) {
                        // STOP / leaving the lobby ran while the system was still starting it
                        try {
                            reservation.close();
                        } catch (Throwable ignored) {
                        }
                        sReservation = null;
                        sState = "idle";
                        sSsid = "";
                        sPass = "";
                        sError = "";
                        Log.i(TAG, "hotspot started after cancel: closed");
                        return;
                    }
                    sReservation = reservation;
                    read(reservation);
                    sState = "ready";
                    sError = "";
                }
                Log.i(TAG, "hotspot ready band=" + sBand);
            }

            @Override
            public void onStopped() {
                synchronized (sLock) {
                    sReservation = null;
                    if (!"failed".equals(sState)) sState = "idle";
                }
            }

            @Override
            public void onFailed(int reason) {
                synchronized (sLock) {
                    sReservation = null;
                }
                fail("hotspot_" + reason);
            }
        }

    }

    // API 30+ config reader in its own class so API 26-29 devices never resolve
    // android.net.wifi.SoftApConfiguration while loading Api26.
    private static final class Api30Read {
        static void read(Object reservation) {
            try {
                android.net.wifi.SoftApConfiguration c =
                        ((WifiManager.LocalOnlyHotspotReservation) reservation).getSoftApConfiguration();
                if (c == null) return;
                sSsid = c.getSsid() == null ? "" : c.getSsid();
                sPass = c.getPassphrase() == null ? "" : c.getPassphrase();
                // The public SDK (compileSdk 31) exposes neither getBand() nor a band-choosing
                // builder for LocalOnlyHotspot, so the band stays "auto" here. Mode A (router)
                // is the only way to guarantee 5 GHz.
                sBand = "auto";
            } catch (Throwable t) {
                Log.w(TAG, "softap config: " + t);
            }
        }
    }

}
