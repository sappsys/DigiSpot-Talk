package io.github.sappsys.digispottalk;

import android.app.AlarmManager;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.provider.Settings;

import androidx.core.content.FileProvider;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.io.File;
import java.util.HashSet;
import java.util.Set;

public final class PlatformBridge {
    public static final String CHANNEL_ALERTS = "digispottalk_alerts";
    public static final String CHANNEL_LISTEN = "digispottalk_listen";
    private static final String PREFS = "digispottalk_platform";
    private static final int SMS_NOTIFICATION_ID = 4100;

    private static boolean sNativeReady = false;

    private PlatformBridge() {}

    public static native void nativeNetTapped(String netId);
    public static native void nativeSmsTapped(String threadId);
    public static native void nativeNetDelivered(String netId);
    public static native void nativeConfigTransferDone(boolean ok, String kind);

    public static void setNativeReady(Context context, boolean ready) {
        sNativeReady = ready;
        if (ready) {
            ensureChannels(context);
            drainPendingTaps(context);
        }
    }

    public static void ensureChannels(Context context) {
        if (Build.VERSION.SDK_INT < 26) {
            return;
        }
        NotificationManager nm = (NotificationManager) context.getSystemService(Context.NOTIFICATION_SERVICE);
        NotificationChannel alerts = new NotificationChannel(CHANNEL_ALERTS, "DigiSpot Talk alerts", NotificationManager.IMPORTANCE_HIGH);
        alerts.setDescription("Net reminders and DMR messages");
        NotificationChannel listen = new NotificationChannel(CHANNEL_LISTEN, "DigiSpot Talk listening", NotificationManager.IMPORTANCE_LOW);
        listen.setDescription("Keeps receive audio running");
        nm.createNotificationChannel(alerts);
        nm.createNotificationChannel(listen);
    }

    public static void postSms(Context context, String threadId, String title, String body) {
        ensureChannels(context);
        Notification.Builder builder = notification(context, CHANNEL_ALERTS, title, body);
        builder.setContentIntent(tapIntent(context, "sms", threadId == null ? "" : threadId, 8100));
        builder.setAutoCancel(true);
        notify(context, SMS_NOTIFICATION_ID, builder.build());
    }

    public static void showFromAlarm(Context context, Intent intent) {
        ensureChannels(context);
        String id = intent.getStringExtra("id");
        String netId = intent.getStringExtra("netId");
        String title = intent.getStringExtra("title");
        String body = intent.getStringExtra("body");
        Notification.Builder builder = notification(context, CHANNEL_ALERTS, title, body);
        builder.setContentIntent(tapIntent(context, "net", netId == null ? "" : netId, 8200 + stableCode(id)));
        builder.setAutoCancel(true);
        notify(context, 5000 + stableCode(id), builder.build());
        if (sNativeReady && netId != null) {
            nativeNetDelivered(netId);
        }
    }

    public static void handleTap(Context context, Intent intent) {
        String kind = intent.getStringExtra("tapKind");
        String id = intent.getStringExtra("tapId");
        if (kind == null || id == null) {
            return;
        }
        if (!dispatchTap(kind, id)) {
            SharedPreferences prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
            prefs.edit().putString("pending_kind", kind).putString("pending_id", id).apply();
        }
        Intent launch = context.getPackageManager().getLaunchIntentForPackage(context.getPackageName());
        if (launch != null) {
            launch.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_SINGLE_TOP | Intent.FLAG_ACTIVITY_CLEAR_TOP);
            try {
                context.startActivity(launch);
            } catch (RuntimeException ignored) {
            }
        }
    }

    public static void drainPendingTaps(Context context) {
        SharedPreferences prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
        String kind = prefs.getString("pending_kind", null);
        String id = prefs.getString("pending_id", null);
        if (kind == null || id == null) {
            return;
        }
        if (dispatchTap(kind, id)) {
            prefs.edit().remove("pending_kind").remove("pending_id").apply();
        }
    }

    public static void replaceAlerts(Context context, String[] ids, String[] netIds, String[] titles, String[] bodies, long[] whenMs) {
        AlarmManager am = (AlarmManager) context.getSystemService(Context.ALARM_SERVICE);
        SharedPreferences prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
        Set<String> previous = prefs.getStringSet("alert_ids", new HashSet<String>());
        for (String oldId : previous) {
            PendingIntent pi = alarmIntent(context, oldId, "", "", "", 0L, PendingIntent.FLAG_NO_CREATE);
            if (pi != null) {
                am.cancel(pi);
                pi.cancel();
            }
        }
        Set<String> next = new HashSet<String>();
        JSONArray stored = new JSONArray();
        int count = ids == null ? 0 : ids.length;
        long now = System.currentTimeMillis();
        for (int i = 0; i < count; ++i) {
            if (whenMs[i] <= now + 1500L) {
                continue;
            }
            scheduleOne(context, am, ids[i], netIds[i], titles[i], bodies[i], whenMs[i]);
            next.add(ids[i]);
            try {
                JSONObject o = new JSONObject();
                o.put("id", ids[i]);
                o.put("netId", netIds[i]);
                o.put("title", titles[i]);
                o.put("body", bodies[i]);
                o.put("when", whenMs[i]);
                stored.put(o);
            } catch (JSONException ignored) {
            }
        }
        // Keep the whole schedule (not just ids) so BootReceiver can re-arm it after a
        // reboot or app update without waiting for the Qt side to start.
        prefs.edit()
                .putStringSet("alert_ids", next)
                .putString("alert_schedule", stored.toString())
                .apply();
    }

    public static void rescheduleStoredAlerts(Context context) {
        SharedPreferences prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
        String json = prefs.getString("alert_schedule", null);
        if (json == null || json.isEmpty()) {
            return;
        }
        AlarmManager am = (AlarmManager) context.getSystemService(Context.ALARM_SERVICE);
        long now = System.currentTimeMillis();
        Set<String> next = new HashSet<String>();
        JSONArray kept = new JSONArray();
        try {
            JSONArray arr = new JSONArray(json);
            for (int i = 0; i < arr.length(); ++i) {
                JSONObject o = arr.optJSONObject(i);
                if (o == null) {
                    continue;
                }
                long when = o.optLong("when", 0L);
                String id = o.optString("id", "");
                if (id.isEmpty() || when <= now + 1500L) {
                    continue;
                }
                scheduleOne(context, am, id, o.optString("netId", ""), o.optString("title", ""),
                        o.optString("body", ""), when);
                next.add(id);
                kept.put(o);
            }
        } catch (JSONException ex) {
            return;
        }
        prefs.edit()
                .putStringSet("alert_ids", next)
                .putString("alert_schedule", kept.toString())
                .apply();
    }

    private static void scheduleOne(Context context, AlarmManager am, String id, String netId, String title, String body, long whenMs) {
        PendingIntent pi = alarmIntent(context, id, netId, title, body, whenMs, PendingIntent.FLAG_UPDATE_CURRENT);
        try {
            if (Build.VERSION.SDK_INT >= 31 && !am.canScheduleExactAlarms()) {
                am.setAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, whenMs, pi);
            } else {
                am.setExactAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, whenMs, pi);
            }
        } catch (SecurityException ex) {
            am.setAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, whenMs, pi);
        }
    }

    public static boolean canScheduleExactAlarms(Context context) {
        if (Build.VERSION.SDK_INT < 31) {
            return true;
        }
        AlarmManager am = (AlarmManager) context.getSystemService(Context.ALARM_SERVICE);
        return am.canScheduleExactAlarms();
    }

    /** Opens the system "Alarms & reminders" page so the user can allow exact alarms. */
    public static void openExactAlarmSettings(Context context) {
        if (Build.VERSION.SDK_INT < 31) {
            return;
        }
        Intent intent = new Intent(Settings.ACTION_REQUEST_SCHEDULE_EXACT_ALARM);
        intent.setData(Uri.parse("package:" + context.getPackageName()));
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        try {
            context.startActivity(intent);
        } catch (RuntimeException ignored) {
        }
    }

    private static boolean dispatchTap(String kind, String id) {
        if (!sNativeReady) {
            return false;
        }
        if ("sms".equals(kind)) {
            nativeSmsTapped(id);
            return true;
        }
        if ("net".equals(kind)) {
            nativeNetTapped(id);
            return true;
        }
        return true;
    }

    private static PendingIntent alarmIntent(Context context, String id, String netId, String title, String body, long whenMs, int mutabilityBase) {
        Intent intent = new Intent(context, AlertReceiver.class);
        intent.setAction("io.github.sappsys.digispottalk.ALERT_FIRE");
        intent.setData(Uri.parse("digispottalk://alert/" + Uri.encode(id)));
        intent.putExtra("kind", "fire");
        intent.putExtra("id", id);
        intent.putExtra("netId", netId);
        intent.putExtra("title", title);
        intent.putExtra("body", body);
        intent.putExtra("when", whenMs);
        int flags = mutabilityBase | PendingIntent.FLAG_IMMUTABLE;
        return PendingIntent.getBroadcast(context, stableCode(id), intent, flags);
    }

    private static PendingIntent tapIntent(Context context, String kind, String id, int requestCode) {
        Intent intent = new Intent(context, AlertReceiver.class);
        intent.setAction("io.github.sappsys.digispottalk.ALERT_TAP");
        intent.setData(Uri.parse("digispottalk://tap/" + kind + "/" + Uri.encode(id)));
        intent.putExtra("kind", "tap");
        intent.putExtra("tapKind", kind);
        intent.putExtra("tapId", id);
        return PendingIntent.getBroadcast(context, requestCode, intent, PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);
    }

    private static Notification.Builder notification(Context context, String channel, String title, String body) {
        Notification.Builder builder = new Notification.Builder(context, channel);
        int icon = context.getApplicationInfo().icon;
        if (icon == 0) {
            icon = android.R.drawable.stat_sys_headset;
        }
        return builder.setSmallIcon(icon)
                .setContentTitle(title == null ? "DigiSpot Talk" : title)
                .setContentText(body == null ? "" : body)
                .setStyle(new Notification.BigTextStyle().bigText(body == null ? "" : body));
    }

    private static void notify(Context context, int id, Notification notification) {
        NotificationManager nm = (NotificationManager) context.getSystemService(Context.NOTIFICATION_SERVICE);
        nm.notify(id, notification);
    }

    private static int stableCode(String id) {
        return id == null ? 0 : id.hashCode();
    }

    public static boolean canInstallPackages(Context context) {
        if (Build.VERSION.SDK_INT < 26) {
            return true;
        }
        return context.getPackageManager().canRequestPackageInstalls();
    }

    public static void openUnknownSourcesSettings(Context context) {
        Intent intent = new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES);
        intent.setData(Uri.parse("package:" + context.getPackageName()));
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        try {
            context.startActivity(intent);
        } catch (RuntimeException ignored) {
        }
    }

    public static boolean installApk(Context context, String path) {
        if (path == null || path.isEmpty()) {
            return false;
        }
        File apk = new File(path);
        if (!apk.isFile()) {
            return false;
        }
        Uri uri = FileProvider.getUriForFile(context, context.getPackageName() + ".qtprovider", apk);
        Intent intent = new Intent(Intent.ACTION_VIEW);
        intent.setDataAndType(uri, "application/vnd.android.package-archive");
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_GRANT_READ_URI_PERMISSION);
        try {
            context.startActivity(intent);
            return true;
        } catch (RuntimeException ex) {
            return false;
        }
    }

    public static void beginConfigTransfer(Context context, String mode, String path) {
        Intent intent = new Intent(context, ConfigTransferActivity.class);
        intent.putExtra(ConfigTransferActivity.EXTRA_MODE, mode);
        intent.putExtra(ConfigTransferActivity.EXTRA_PATH, path);
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        context.startActivity(intent);
    }

    public static void restartApp(Context context) {
        PackageManager pm = context.getPackageManager();
        Intent launch = pm.getLaunchIntentForPackage(context.getPackageName());
        if (launch == null) {
            return;
        }
        launch.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK);
        context.startActivity(launch);
        Runtime.getRuntime().exit(0);
    }
}
