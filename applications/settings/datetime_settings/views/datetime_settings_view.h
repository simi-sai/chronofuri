#pragma once

#include <furi_hal.h>
#include <gui/view.h>
#include <gui/elements.h>
#include <assets_icons.h>
#include <locale/locale.h>

typedef struct DateTimeSettingsView DateTimeSettingsView;

/**
 * @brief Allocate a new date and time settings view.
 * 
 * @param event_loop The event loop used by the view.
 * @return A pointer to the newly allocated view.
 */
DateTimeSettingsView* datetime_settings_view_alloc(FuriEventLoop* event_loop);

/**
 * @brief Free the date and time settings view.
 * 
 * @param instance The view instance to free.
 */
void datetime_settings_view_free(DateTimeSettingsView* instance);

/**
 * @brief Get the GUI view associated with the date and time settings view.
 * 
 * @param instance The date and time settings view instance.
 * @return A pointer to its GUI view.
 */
View* datetime_settings_view_get_view(DateTimeSettingsView* instance);
