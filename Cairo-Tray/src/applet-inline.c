/**
* Cairo-Tray: Inline mode.
* Each tray item gets its own full-size icon in the main dock,
* placed at the applet's position, so the section grows and shrinks.
*/

#include <stdlib.h>
#include "applet-struct.h"
#include "applet-inline.h"

// Icons we placed directly in the main dock, in display order.
static GList *s_pInlineIcons = NULL;

// Gap between consecutive tray icons' order values (kept tiny so they stay before the next applet).
#define CD_TRAY_ORDER_STEP 0.001

GldiContainer *cd_tray_get_items_container (void)
{
	if (myConfig.bInlineMode)
		return myContainer;
	return (myIcon->pSubDock ? CAIRO_CONTAINER (myIcon->pSubDock) : NULL);
}

void cd_tray_inline_add_icon (Icon *pIcon)
{
	g_return_if_fail (pIcon != NULL && myContainer != NULL);
	
	// place it after the last tray icon (or right at the applet's own position for the first one).
	double fOrder = myIcon->fOrder;
	GList *ic;
	for (ic = s_pInlineIcons; ic != NULL; ic = ic->next)
	{
		Icon *pOther = ic->data;
		if (pOther->fOrder > fOrder)
			fOrder = pOther->fOrder;
	}
	pIcon->fOrder = fOrder + CD_TRAY_ORDER_STEP;
	pIcon->iGroup = myIcon->iGroup;  // same group as the applet, so separators stay correct.
	
	s_pInlineIcons = g_list_append (s_pInlineIcons, pIcon);
	gldi_icon_insert_in_container (pIcon, myContainer, CAIRO_DOCK_ANIMATE_ICON);
}

void cd_tray_inline_remove_icon (Icon *pIcon)
{
	if (pIcon == NULL || g_list_find (s_pInlineIcons, pIcon) == NULL)
		return;
	s_pInlineIcons = g_list_remove (s_pInlineIcons, pIcon);
	gldi_icon_detach (pIcon);
	gldi_object_unref (GLDI_OBJECT (pIcon));
}

void cd_tray_inline_remove_all (void)
{
	while (s_pInlineIcons != NULL)
		cd_tray_inline_remove_icon (s_pInlineIcons->data);
}

gboolean cd_tray_inline_owns_icon (Icon *pIcon)
{
	return (pIcon != NULL && g_list_find (s_pInlineIcons, pIcon) != NULL);
}

GList *cd_tray_inline_get_icons (void)
{
	return s_pInlineIcons;
}
