/*
    Desktop (Windows / Linux) versions of the platform notification hooks.
    Android has its own implementations in android_platform.cpp.

    Copyright (C) 2026 M8NLR
    GPL-3.0-or-later
*/

#include "platform_notifications.h"

void platform_notifications_init(DSNotificationTapCallback, DSNotificationDeliveredCallback)
{
}

void platform_notifications_request_permission(DSNotificationPermissionCallback cb)
{
    if (cb)
        cb(false);
}

void platform_notifications_check_permission(DSNotificationPermissionCallback cb)
{
    if (cb)
        cb(false);
}

void platform_notifications_replace_scheduled_alerts(const std::vector<DSScheduledAlert> &)
{
}

void platform_notifications_set_sms_tap_callback(DSSmsNotificationTapCallback)
{
}

void platform_notifications_post_sms_alert(const QString &, const QString &, const QString &)
{
}

bool platform_notifications_can_schedule_exact_alarms()
{
    return true;
}

void platform_notifications_open_exact_alarm_settings()
{
}
