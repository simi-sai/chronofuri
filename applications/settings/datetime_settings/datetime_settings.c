#include "datetime_settings.h"

static bool datetime_settings_back_event_callback(void* context) {
    UNUSED(context);
    return false;
}

DateTimeSettings* datetime_settings_alloc() {
    DateTimeSettings* app = malloc(sizeof(DateTimeSettings));

    app->gui = furi_record_open(RECORD_GUI);

    app->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);

    view_dispatcher_set_navigation_event_callback(
        app->view_dispatcher, datetime_settings_back_event_callback);

    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    app->datetime_view =
        datetime_settings_view_alloc(view_dispatcher_get_event_loop(app->view_dispatcher));
    view_dispatcher_add_view(
        app->view_dispatcher,
        DateTimeSettingsViewDatetime,
        datetime_settings_view_get_view(app->datetime_view));

    view_dispatcher_switch_to_view(app->view_dispatcher, DateTimeSettingsViewDatetime);

    return app;
}

void datetime_settings_free(DateTimeSettings* app) {
    furi_assert(app);

    // Views
    view_dispatcher_remove_view(app->view_dispatcher, DateTimeSettingsViewDatetime);

    datetime_settings_view_free(app->datetime_view);

    // View dispatcher
    view_dispatcher_free(app->view_dispatcher);

    // Close records
    furi_record_close(RECORD_GUI);

    free(app);
}

int32_t datetime_settings(void* p) {
    UNUSED(p);
    DateTimeSettings* datetime_settings = datetime_settings_alloc();

    view_dispatcher_run(datetime_settings->view_dispatcher);

    datetime_settings_free(datetime_settings);

    return 0;
}
