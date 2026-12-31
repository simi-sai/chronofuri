#pragma once

#include "views/datetime_settings_view.h"

#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/variable_item_list.h>

typedef struct {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    DateTimeSettingsView* datetime_view;
} DateTimeSettings;

typedef enum {
    DateTimeSettingsViewDatetime,
} DateTimeSettingsViewType;
