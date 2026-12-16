/**
* GMenu: Session submenu (lock, switch user, suspend, hibernate, log out, restart, shut down).
* Works with any window manager (Openbox, Compiz, ...): everything goes through
* systemd-logind and the display manager (LightDM) over D-Bus.
*/

#ifndef __APPLET_SESSION__
#define  __APPLET_SESSION__

#include <cairo-dock.h>

// Which items the Session submenu shows (bits of myConfig.iSessionItems), in settings order.
#define CD_SESSION_LOCK        (1 << 0)
#define CD_SESSION_SWITCH_USER (1 << 1)
#define CD_SESSION_SUSPEND     (1 << 2)
#define CD_SESSION_HIBERNATE   (1 << 3)
#define CD_SESSION_HYBRID      (1 << 4)
#define CD_SESSION_SCHEDULE    (1 << 5)
#define CD_SESSION_LOGOUT      (1 << 6)
#define CD_SESSION_RESTART     (1 << 7)
#define CD_SESSION_SHUTDOWN    (1 << 8)

void cd_session_append_submenu (GtkWidget *pMenu);

#endif
