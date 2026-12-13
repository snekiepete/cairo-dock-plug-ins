/**
* GMenu: menu style options (icon size in the menu, menu font).
*/

#ifndef __APPLET_MENU_STYLE__
#define  __APPLET_MENU_STYLE__

#include <cairo-dock.h>

// Applies myConfig.iMenuIconSize and myConfig.cMenuFont, and remembers them in myData.
void cd_menu_style_apply (void);

// TRUE if the style options differ from what is currently applied.
gboolean cd_menu_style_changed (void);

// Removes the font rule and frees what cd_menu_style_apply() kept.
void cd_menu_style_free (void);

#endif
