#ifndef __APPLET_INLINE__
#define  __APPLET_INLINE__

#include <cairo-dock.h>
#include "applet-struct.h"

GldiContainer *cd_tray_get_items_container (void);
void cd_tray_inline_add_icon (Icon *pIcon);
void cd_tray_inline_remove_icon (Icon *pIcon);
void cd_tray_inline_remove_all (void);
gboolean cd_tray_inline_owns_icon (Icon *pIcon);
GList *cd_tray_inline_get_icons (void);

// Same as Cairo-Dock's CD_APPLET_ON_*_BEGIN macros, but they also accept
// clicks/scrolls on our inline icons in the main dock.
#define CD_TRAY_IS_MINE(pClickedIcon, pClickedContainer) \
	(pClickedIcon == myIcon \
	|| (myIcon != NULL && pClickedContainer == CAIRO_CONTAINER (myIcon->pSubDock)) \
	|| pClickedContainer == CAIRO_CONTAINER (myDesklet) \
	|| cd_tray_inline_owns_icon (pClickedIcon))

#define CD_TRAY_ON_CLICK_BEGIN \
CD_APPLET_ON_CLICK_PROTO \
{ \
	g_pCurrentModule = myApplet;\
	if (CD_TRAY_IS_MINE (pClickedIcon, pClickedContainer)) \
	{

#define CD_TRAY_ON_MIDDLE_CLICK_BEGIN \
CD_APPLET_ON_MIDDLE_CLICK_PROTO \
{ \
	g_pCurrentModule = myApplet;\
	if (CD_TRAY_IS_MINE (pClickedIcon, pClickedContainer)) \
	{

#define CD_TRAY_ON_SCROLL_BEGIN \
CD_APPLET_ON_SCROLL_PROTO \
{ \
	g_pCurrentModule = myApplet;\
	if (pClickedIcon != NULL && CD_TRAY_IS_MINE (pClickedIcon, pClickedContainer)) \
	{

#endif
