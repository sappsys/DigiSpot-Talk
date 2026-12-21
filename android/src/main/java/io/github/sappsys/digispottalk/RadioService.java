package io.github.sappsys.digispottalk;

import android.app.Notification;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.os.Build;
import android.os.IBinder;
import android.util.Log;

public class RadioService extends Service {
    private static final int NOTIFICATION_ID = 42;
    private static final String TAG = "DigiSpotTalkRadioService";

    public static void start(Context context) {
        Intent intent = new Intent(context, RadioService.class);
        try {
            if (Build.VERSION.SDK_INT >= 26) {
                context.startForegroundService(intent);
            } else {
                context.startService(intent);
            }
        } catch (RuntimeException ex) {
            // Typically ForegroundServiceStartNotAllowedException when called while the
            // app is in the background. Must be started from the foreground.
            Log.w(TAG, "Could not start foreground service: " + ex);
        }
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        PlatformBridge.ensureChannels(this);
        int icon = getApplicationInfo().icon;
        if (icon == 0) {
            icon = android.R.drawable.stat_sys_headset;
        }
        Notification notification = new Notification.Builder(this, PlatformBridge.CHANNEL_LISTEN)
                .setSmallIcon(icon)
                .setContentTitle("DigiSpot Talk")
                .setContentText("Listening")
                .setOngoing(true)
                .build();
        try {
            if (Build.VERSION.SDK_INT >= 30) {
                // Background mic capture needs the microphone type from Android 11 on.
                // The manifest declares microphone|mediaPlayback; pass both here too.
                startForeground(NOTIFICATION_ID, notification,
                        ServiceInfo.FOREGROUND_SERVICE_TYPE_MICROPHONE
                                | ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK);
            } else if (Build.VERSION.SDK_INT >= 29) {
                startForeground(NOTIFICATION_ID, notification, ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK);
            } else {
                startForeground(NOTIFICATION_ID, notification);
            }
        } catch (RuntimeException ex) {
            // On API 34+ starting a microphone-type service from the background throws
            // (and RECORD_AUDIO must already be granted). Log it, stop, and do NOT ask to
            // be restarted: START_STICKY would bring us straight back into the same failure.
            Log.e(TAG, "startForeground failed; background audio will stop: " + ex);
            stopSelf();
            return START_NOT_STICKY;
        }
        return START_STICKY;
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }
}
