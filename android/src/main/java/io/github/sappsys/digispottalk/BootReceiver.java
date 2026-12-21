package io.github.sappsys.digispottalk;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;

/**
 * Re-arms net reminder alarms after a reboot or an app update. AlarmManager forgets
 * every alarm in both cases; PlatformBridge keeps the full schedule in its prefs so
 * it can be restored without starting the Qt side.
 */
public class BootReceiver extends BroadcastReceiver {
    @Override
    public void onReceive(Context context, Intent intent) {
        if (intent == null) {
            return;
        }
        String action = intent.getAction();
        if (Intent.ACTION_BOOT_COMPLETED.equals(action)
                || Intent.ACTION_MY_PACKAGE_REPLACED.equals(action)) {
            PlatformBridge.rescheduleStoredAlerts(context);
        }
    }
}
