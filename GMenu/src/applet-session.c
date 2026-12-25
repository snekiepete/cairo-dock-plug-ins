/**
* GMenu: Session submenu.
*
* Everything goes through D-Bus so it works the same under any window manager
* (Openbox, Compiz, ...):
*  - power actions, log out, scheduled shut-down: systemd-logind (org.freedesktop.login1)
*  - lock screen, switch user: the display manager (LightDM: org.freedesktop.DisplayManager),
*    with logind's LockSession as a fallback for locking.
*  - user list: AccountsService (org.freedesktop.Accounts).
*
* Based on the actions of the Logout applet.
*/

#include <string.h>
#include "applet-struct.h"
#include "applet-session.h"

#define LOGIND        "org.freedesktop.login1"
#define LOGIND_PATH   "/org/freedesktop/login1"
#define LOGIND_IFACE  "org.freedesktop.login1.Manager"
#define DM            "org.freedesktop.DisplayManager"
#define DM_SEAT_IFACE "org.freedesktop.DisplayManager.Seat"
#define ACCOUNTS      "org.freedesktop.Accounts"
#define PROPS_IFACE   "org.freedesktop.DBus.Properties"

typedef void (*CDSessionAction) (void);


  ////////////////
 /// D-BUS    ///
////////////////

static GVariant *_call (const gchar *cDest, const gchar *cPath, const gchar *cIface, const gchar *cMethod,
	GVariant *pParams, const GVariantType *pReplyType, GError **error)
{
	GDBusConnection *pBus = g_bus_get_sync (G_BUS_TYPE_SYSTEM, NULL, error);
	if (pBus == NULL)
	{
		if (pParams) g_variant_unref (g_variant_ref_sink (pParams));
		return NULL;
	}
	GVariant *r = g_dbus_connection_call_sync (pBus, cDest, cPath, cIface, cMethod,
		pParams, pReplyType, G_DBUS_CALL_FLAGS_ALLOW_INTERACTIVE_AUTHORIZATION,
		10000, NULL, error);
	g_object_unref (pBus);
	return r;
}

static void _report_error (const gchar *cWhat, GError *error)
{
	cd_warning ("%s %s", cWhat, error->message);
	gchar *cMessage = g_strdup_printf ("%s\n%s", cWhat, error->message);
	gldi_dialog_show_temporary_with_icon (cMessage, myIcon, myContainer, 15000, "same icon");
	g_free (cMessage);
	g_error_free (error);
}

// logind Can* methods answer "yes", "no", "challenge" or "na".
static gboolean _logind_can (const gchar *cMethod)
{
	GError *error = NULL;
	GVariant *r = _call (LOGIND, LOGIND_PATH, LOGIND_IFACE, cMethod, NULL, G_VARIANT_TYPE ("(s)"), &error);
	if (r == NULL)
	{
		cd_debug ("logind %s: %s", cMethod, error->message);
		g_error_free (error);
		return FALSE;
	}
	const gchar *cAnswer = NULL;
	g_variant_get (r, "(&s)", &cAnswer);
	gboolean bCan = (cAnswer && (strcmp (cAnswer, "yes") == 0 || strcmp (cAnswer, "challenge") == 0));
	g_variant_unref (r);
	return bCan;
}

static gboolean _logind (const gchar *cMethod, GVariant *pParams)
{
	GError *error = NULL;
	GVariant *r = _call (LOGIND, LOGIND_PATH, LOGIND_IFACE, cMethod, pParams, NULL, &error);
	if (r == NULL)
	{
		_report_error (D_("The session manager (logind) refused this action:"), error);
		return FALSE;
	}
	g_variant_unref (r);
	return TRUE;
}

static const gchar *_session_id (void)
{
	const gchar *cId = g_getenv ("XDG_SESSION_ID");
	return (cId && *cId) ? cId : "auto";
}

static gboolean _seat_has_guest (void)
{
	const gchar *cSeat = g_getenv ("XDG_SEAT_PATH");
	if (cSeat == NULL)
		return FALSE;
	GError *error = NULL;
	GVariant *r = _call (DM, cSeat, PROPS_IFACE, "Get",
		g_variant_new ("(ss)", DM_SEAT_IFACE, "HasGuestAccount"), G_VARIANT_TYPE ("(v)"), &error);
	if (r == NULL)
	{
		g_error_free (error);
		return FALSE;
	}
	GVariant *v = NULL;
	g_variant_get (r, "(v)", &v);
	gboolean bHasGuest = g_variant_is_of_type (v, G_VARIANT_TYPE_BOOLEAN) ? g_variant_get_boolean (v) : FALSE;
	g_variant_unref (v);
	g_variant_unref (r);
	return bHasGuest;
}


  ////////////////
 /// ACTIONS  ///
////////////////

static void _do_power_off (void)
{
	gldi_object_notify (&myModuleObjectMgr, NOTIFICATION_LOGOUT);
	_logind ("PowerOff", g_variant_new ("(b)", TRUE));
}

static void _do_reboot (void)
{
	gldi_object_notify (&myModuleObjectMgr, NOTIFICATION_LOGOUT);
	_logind ("Reboot", g_variant_new ("(b)", TRUE));
}

static void _do_log_out (void)
{
	// Ending the session through logind works with any window manager (Openbox, Compiz, ...).
	gldi_object_notify (&myModuleObjectMgr, NOTIFICATION_LOGOUT);
	_logind ("TerminateSession", g_variant_new ("(s)", _session_id ()));
}

static void _on_answer (int iClickedButton, G_GNUC_UNUSED GtkWidget *pInteractiveWidget, gpointer data, G_GNUC_UNUSED CairoDialog *pDialog)
{
	if (iClickedButton == 0 || iClickedButton == -1)  // 'OK' button or Enter.
		((CDSessionAction) data) ();
}

static void _confirm (const gchar *cMessage, const gchar *cIconName, CDSessionAction pAction)
{
	gchar *cIconPath = cairo_dock_search_icon_s_path (cIconName, 32);
	gldi_dialog_show (cMessage, myIcon, myContainer, 0, cIconPath ? cIconPath : "same icon",
		NULL, (CairoDockActionOnAnswerFunc) _on_answer, (gpointer) pAction, NULL);
	g_free (cIconPath);
}

static void _on_shut_down (G_GNUC_UNUSED GtkMenuItem *pItem, G_GNUC_UNUSED gpointer data)
{
	_confirm (D_("Shut down the computer?"), "system-shutdown", _do_power_off);
}

static void _on_restart (G_GNUC_UNUSED GtkMenuItem *pItem, G_GNUC_UNUSED gpointer data)
{
	_confirm (D_("Restart the computer?"), "system-reboot", _do_reboot);
}

static void _on_log_out (G_GNUC_UNUSED GtkMenuItem *pItem, G_GNUC_UNUSED gpointer data)
{
	_confirm (D_("Close the current session?"), "system-log-out", _do_log_out);
}

static void _on_sleep (G_GNUC_UNUSED GtkMenuItem *pItem, gpointer cMethod)
{
	_logind ((const gchar *) cMethod, g_variant_new ("(b)", TRUE));  // Suspend, Hibernate or HybridSleep
}

static void _on_lock (G_GNUC_UNUSED GtkMenuItem *pItem, G_GNUC_UNUSED gpointer data)
{
	// LightDM can lock the session itself (same as 'dm-tool lock').
	const gchar *cSeat = g_getenv ("XDG_SEAT_PATH");
	if (cSeat != NULL)
	{
		GError *error = NULL;
		GVariant *r = _call (DM, cSeat, DM_SEAT_IFACE, "Lock", NULL, NULL, &error);
		if (r != NULL)
		{
			g_variant_unref (r);
			return;
		}
		cd_warning ("display manager couldn't lock: %s", error->message);
		g_error_free (error);
	}
	// fallback: ask logind; a screen locker listening to it will lock.
	_logind ("LockSession", g_variant_new ("(s)", _session_id ()));
}

static void _on_switch_user (G_GNUC_UNUSED GtkMenuItem *pItem, gchar *cUserName)
{
	const gchar *cSeat = g_getenv ("XDG_SEAT_PATH");
	g_return_if_fail (cSeat != NULL);
	GError *error = NULL;
	GVariant *r;
	// lock this session first, so coming back to it always asks for the password
	r = _call (DM, cSeat, DM_SEAT_IFACE, "Lock", NULL, NULL, NULL);
	if (r != NULL)
		g_variant_unref (r);
	if (cUserName != NULL)
		r = _call (DM, cSeat, DM_SEAT_IFACE, "SwitchToUser", g_variant_new ("(ss)", cUserName, ""), NULL, &error);
	else  // guest
		r = _call (DM, cSeat, DM_SEAT_IFACE, "SwitchToGuest", g_variant_new ("(s)", ""), NULL, &error);
	if (r != NULL)
		g_variant_unref (r);
	else
		_report_error (D_("Couldn't switch user:"), error);
}

static void _on_schedule (G_GNUC_UNUSED GtkMenuItem *pItem, gpointer pMinutes)
{
	guint iMinutes = GPOINTER_TO_UINT (pMinutes);
	guint64 iWhen = (guint64) g_get_real_time () + (guint64) iMinutes * 60 * G_USEC_PER_SEC;
	if (_logind ("ScheduleShutdown", g_variant_new ("(st)", "poweroff", iWhen)))
	{
		GDateTime *t = g_date_time_new_now_local ();
		GDateTime *t2 = g_date_time_add_minutes (t, iMinutes);
		gchar *cTime = g_date_time_format (t2, "%-I:%M %p");
		gchar *cMessage = g_strdup_printf (D_("The computer will shut down at %s."), cTime);
		gldi_dialog_show_temporary_with_icon (cMessage, myIcon, myContainer, 6000, "same icon");
		g_free (cMessage);
		g_free (cTime);
		g_date_time_unref (t2);
		g_date_time_unref (t);
	}
}

static void _on_cancel_schedule (G_GNUC_UNUSED GtkMenuItem *pItem, G_GNUC_UNUSED gpointer data)
{
	if (_logind ("CancelScheduledShutdown", NULL))
		gldi_dialog_show_temporary_with_icon (D_("Scheduled shut-down cancelled."), myIcon, myContainer, 4000, "same icon");
}


// Session items use the same icon size as the applications in the menu (GMenu's "Menu icon size"):
// we build the image ourselves at that size and put it on the item.
static void _size_icon (GtkWidget *pItem, const gchar *cIcon)
{
	if (pItem == NULL || cIcon == NULL || *cIcon == '\0')
		return;
	gint iSize = myData.iPanelDefaultMenuIconSize;
	GtkWidget *pImage = NULL;
	if (*cIcon == '/')  // a file, e.g. a user's photo
	{
		GdkPixbuf *pixbuf = gdk_pixbuf_new_from_file_at_size (cIcon, iSize, iSize, NULL);
		if (pixbuf)
		{
			pImage = gtk_image_new_from_pixbuf (pixbuf);
			g_object_unref (pixbuf);
		}
	}
	else  // an icon name from the theme
	{
		pImage = gtk_image_new_from_icon_name (cIcon, GTK_ICON_SIZE_MENU);
		gtk_image_set_pixel_size (GTK_IMAGE (pImage), iSize);
	}
	if (pImage)
		gldi_menu_item_set_image (pItem, pImage);
}

static GtkWidget *_add_item (GtkWidget *pMenu, const gchar *cLabel, const gchar *cIcon, GCallback pFunction, gpointer pData)
{
	GtkWidget *pItem = gldi_menu_add_item (pMenu, cLabel, cIcon, pFunction, pData);
	_size_icon (pItem, cIcon);
	return pItem;
}

static GtkWidget *_add_sub_menu (GtkWidget *pMenu, const gchar *cLabel, const gchar *cIcon, GtkWidget **pItemPtr)
{
	GtkWidget *pItem = NULL;
	GtkWidget *pSubMenu = gldi_menu_add_sub_menu_full (pMenu, cLabel, cIcon, &pItem);
	_size_icon (pItem, cIcon);
	if (pItemPtr)
		*pItemPtr = pItem;
	return pSubMenu;
}


  ////////////////
 /// USERS    ///
////////////////

// Adds one item per human account (from AccountsService). Returns how many were added.
static int _append_users (GtkWidget *pSubMenu)
{
	GError *error = NULL;
	GVariant *r = _call (ACCOUNTS, "/org/freedesktop/Accounts", ACCOUNTS, "ListCachedUsers",
		NULL, G_VARIANT_TYPE ("(ao)"), &error);
	if (r == NULL)
	{
		cd_debug ("AccountsService: %s", error->message);
		g_error_free (error);
		return 0;
	}
	const gchar *cCurrentUser = g_getenv ("USER");
	int n = 0;
	GVariantIter *it = NULL;
	const gchar *cPath;
	g_variant_get (r, "(ao)", &it);
	while (g_variant_iter_next (it, "&o", &cPath))
	{
		GVariant *p = _call (ACCOUNTS, cPath, PROPS_IFACE, "GetAll",
			g_variant_new ("(s)", "org.freedesktop.Accounts.User"), G_VARIANT_TYPE ("(a{sv})"), NULL);
		if (p == NULL)
			continue;
		GVariant *d = g_variant_get_child_value (p, 0);
		const gchar *cName = NULL, *cRealName = NULL, *cIcon = NULL;
		gboolean bSystem = FALSE;
		g_variant_lookup (d, "UserName", "&s", &cName);
		g_variant_lookup (d, "RealName", "&s", &cRealName);
		g_variant_lookup (d, "IconFile", "&s", &cIcon);
		g_variant_lookup (d, "SystemAccount", "b", &bSystem);
		if (cName && !bSystem)
		{
			gchar *cUser = g_strdup (cName);
			GtkWidget *pItem = _add_item (pSubMenu,
				(cRealName && *cRealName) ? cRealName : cName,
				(cIcon && g_file_test (cIcon, G_FILE_TEST_EXISTS)) ? cIcon : "avatar-default",
				G_CALLBACK (_on_switch_user), cUser);
			g_object_set_data_full (G_OBJECT (pItem), "cd-user-name", cUser, g_free);  // freed with the item.
			if (cCurrentUser && strcmp (cCurrentUser, cName) == 0)
				gtk_widget_set_sensitive (pItem, FALSE);  // that's us.
			n ++;
		}
		g_variant_unref (d);
		g_variant_unref (p);
	}
	g_variant_iter_free (it);
	g_variant_unref (r);
	return n;
}


  ////////////////
 /// MENU     ///
////////////////

void cd_session_append_submenu (GtkWidget *pMenu)
{
	guint iShow = myConfig.iSessionItems;
	if (iShow == 0)
		return;
	GtkWidget *pSession = _add_sub_menu (pMenu, D_("Session"), "system-shutdown", NULL);
	GtkWidget *pItem;
	gboolean bNeedSeparator = FALSE;  // only put a separator between groups that have items.

	// lock / switch user
	if (iShow & CD_SESSION_LOCK)
	{
		_add_item (pSession, D_("Lock screen"), "system-lock-screen", G_CALLBACK (_on_lock), NULL);
		bNeedSeparator = TRUE;
	}
	if ((iShow & CD_SESSION_SWITCH_USER) && g_getenv ("XDG_SEAT_PATH") != NULL)
	{
		GtkWidget *pUserItem = NULL;
		GtkWidget *pUsers = _add_sub_menu (pSession, D_("Switch user"), "system-switch-user", &pUserItem);
		int n = _append_users (pUsers);
		if (_seat_has_guest ())
		{
			_add_item (pUsers, D_("Guest session"), "avatar-default", G_CALLBACK (_on_switch_user), NULL);
			n ++;
		}
		if (n < 2 && pUserItem)  // nobody else to switch to.
			gtk_widget_destroy (pUserItem);
		else
			bNeedSeparator = TRUE;
	}

	// sleep states: only those that are enabled and that the system supports.
	gboolean bSuspend = (iShow & CD_SESSION_SUSPEND) && _logind_can ("CanSuspend");
	gboolean bHibernate = (iShow & CD_SESSION_HIBERNATE) && _logind_can ("CanHibernate");
	gboolean bHybrid = (iShow & CD_SESSION_HYBRID) && _logind_can ("CanHybridSleep");
	if (bSuspend || bHibernate || bHybrid)
	{
		if (bNeedSeparator)
			gldi_menu_add_separator (pSession);
		if (bSuspend)
			_add_item (pSession, D_("Suspend"), "system-suspend", G_CALLBACK (_on_sleep), (gpointer) "Suspend");
		if (bHibernate)
			_add_item (pSession, D_("Hibernate"), "system-hibernate", G_CALLBACK (_on_sleep), (gpointer) "Hibernate");
		if (bHybrid)
			_add_item (pSession, D_("Hybrid Sleep"), "system-hibernate", G_CALLBACK (_on_sleep), (gpointer) "HybridSleep");
		bNeedSeparator = TRUE;
	}

	// leave
	if (iShow & (CD_SESSION_SCHEDULE | CD_SESSION_LOGOUT | CD_SESSION_RESTART | CD_SESSION_SHUTDOWN))
	{
		if (bNeedSeparator)
			gldi_menu_add_separator (pSession);
		gboolean bPowerOff = _logind_can ("CanPowerOff");
		if ((iShow & CD_SESSION_SCHEDULE) && bPowerOff)
		{
			GtkWidget *pSchedule = _add_sub_menu (pSession, D_("Schedule shut down"), "appointment-soon", NULL);
			_add_item (pSchedule, D_("In 15 minutes"), NULL, G_CALLBACK (_on_schedule), GUINT_TO_POINTER (15));
			_add_item (pSchedule, D_("In 30 minutes"), NULL, G_CALLBACK (_on_schedule), GUINT_TO_POINTER (30));
			_add_item (pSchedule, D_("In 1 hour"), NULL, G_CALLBACK (_on_schedule), GUINT_TO_POINTER (60));
			_add_item (pSchedule, D_("In 2 hours"), NULL, G_CALLBACK (_on_schedule), GUINT_TO_POINTER (120));
			gldi_menu_add_separator (pSchedule);
			_add_item (pSchedule, D_("Cancel scheduled shut down"), "process-stop", G_CALLBACK (_on_cancel_schedule), NULL);
		}
		if (iShow & CD_SESSION_LOGOUT)
			_add_item (pSession, D_("Log out"), "system-log-out", G_CALLBACK (_on_log_out), NULL);
		if (iShow & CD_SESSION_RESTART)
		{
			pItem = _add_item (pSession, D_("Restart"), "system-reboot", G_CALLBACK (_on_restart), NULL);
			if (! _logind_can ("CanReboot"))
				gtk_widget_set_sensitive (pItem, FALSE);
		}
		if (iShow & CD_SESSION_SHUTDOWN)
		{
			pItem = _add_item (pSession, D_("Shut down"), "system-shutdown", G_CALLBACK (_on_shut_down), NULL);
			if (! bPowerOff)
				gtk_widget_set_sensitive (pItem, FALSE);
		}
	}
}
