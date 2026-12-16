/**
* GMenu: menu style options.
*
*  - icon size of the applications in the menu (0 = GTK's large-toolbar size, as before)
*  - menu font: applied with a GTK CSS rule for this process (the dock), so it also
*    applies to the dock's other menus. Empty = the system font.
*/

#include <string.h>
#include "applet-struct.h"
#include "applet-menu-style.h"

static void _remove_css (void)
{
	if (myData.pMenuCss != NULL)
	{
		gtk_style_context_remove_provider_for_screen (gdk_screen_get_default (),
			GTK_STYLE_PROVIDER (myData.pMenuCss));
		g_object_unref (myData.pMenuCss);
		myData.pMenuCss = NULL;
	}
}

static gchar *_font_to_css (const gchar *cFont)
{
	PangoFontDescription *fd = pango_font_description_from_string (cFont);
	GString *css = g_string_new ("menu menuitem, menu menuitem label, menu menuitem accelerator {");
	const gchar *cFamily = pango_font_description_get_family (fd);
	if (cFamily && *cFamily)
		g_string_append_printf (css, " font-family: \"%s\";", cFamily);
	gint iSize = pango_font_description_get_size (fd);
	if (iSize > 0)
	{
		if (pango_font_description_get_size_is_absolute (fd))
			g_string_append_printf (css, " font-size: %dpx;", iSize / PANGO_SCALE);
		else
			g_string_append_printf (css, " font-size: %gpt;", (double) iSize / PANGO_SCALE);
	}
	if (pango_font_description_get_set_fields (fd) & PANGO_FONT_MASK_WEIGHT)
		g_string_append_printf (css, " font-weight: %d;", (int) pango_font_description_get_weight (fd));
	if (pango_font_description_get_style (fd) == PANGO_STYLE_ITALIC)
		g_string_append (css, " font-style: italic;");
	g_string_append (css, " }");
	pango_font_description_free (fd);
	return g_string_free (css, FALSE);
}

void cd_menu_style_apply (void)
{
	// icon size of the applications in the menu
	myData.iPanelDefaultMenuIconSize = (myConfig.iMenuIconSize > 0 ?
		myConfig.iMenuIconSize :
		cairo_dock_search_icon_size (GTK_ICON_SIZE_LARGE_TOOLBAR));

	// menu font
	_remove_css ();
	if (myConfig.cMenuFont != NULL && *myConfig.cMenuFont != '\0')
	{
		gchar *cCss = _font_to_css (myConfig.cMenuFont);
		myData.pMenuCss = gtk_css_provider_new ();
		GError *error = NULL;
		if (gtk_css_provider_load_from_data (myData.pMenuCss, cCss, -1, &error))
		{
			gtk_style_context_add_provider_for_screen (gdk_screen_get_default (),
				GTK_STYLE_PROVIDER (myData.pMenuCss),
				GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
		}
		else
		{
			cd_warning ("menu font: %s", error->message);
			g_error_free (error);
			g_object_unref (myData.pMenuCss);
			myData.pMenuCss = NULL;
		}
		g_free (cCss);
	}

	// remember what is applied, to detect changes on reload.
	myData.iMenuIconSize = myConfig.iMenuIconSize;
	g_free (myData.cMenuFont);
	myData.cMenuFont = g_strdup (myConfig.cMenuFont);
}

gboolean cd_menu_style_changed (void)
{
	return (myConfig.iMenuIconSize != myData.iMenuIconSize
		|| g_strcmp0 (myConfig.cMenuFont, myData.cMenuFont) != 0);
}

void cd_menu_style_free (void)
{
	_remove_css ();
	g_free (myData.cMenuFont);
	myData.cMenuFont = NULL;
}
