#include "datetime_settings_view.h"

struct DateTimeSettingsView {
    FuriEventLoopTimer* timer;
    View* view;
};

#define get_state(m, r, c)                                           \
    ((m)->row == (r) && (m)->column == (c) ?                         \
         ((m)->editing ? EditStateActiveEditing : EditStateActive) : \
         EditStateNone)

#define ROW_0_Y (13)
#define ROW_0_H (20)

#define ROW_1_Y (39)
#define ROW_1_H (12)

#define ROW_COUNT    2
#define COLUMN_COUNT 3

typedef struct {
    DateTime current;
    bool editing;
    uint8_t row;
    uint8_t column;
} DateTimeSettingsViewModel;

typedef enum {
    EditStateNone,
    EditStateActive,
    EditStateActiveEditing,
} EditState;

static inline void datetime_settings_view_cleanup_date(DateTime* dt) {
    uint8_t day_per_month =
        datetime_get_days_per_month(datetime_is_leap_year(dt->year), dt->month);
    if(dt->day > day_per_month) {
        dt->day = day_per_month;
    }
}

static inline void datetime_settings_view_draw_block(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    size_t w,
    size_t h,
    Font font,
    EditState state,
    const char* text) {
    canvas_set_color(canvas, ColorBlack);

    if(state != EditStateNone) {
        if(state == EditStateActiveEditing) {
            canvas_draw_icon(canvas, x + w / 2 - 2, y - 1 - 3, &I_SmallArrowUp_3x5);
            canvas_draw_icon(canvas, x + w / 2 - 2, y + h + 1, &I_SmallArrowDown_3x5);
        }
        canvas_draw_rbox(canvas, x, y, w, h, 1);
        canvas_set_color(canvas, ColorWhite);
    } else {
        canvas_draw_rframe(canvas, x, y, w, h, 1);
    }

    canvas_set_font(canvas, font);
    canvas_draw_str_aligned(canvas, x + w / 2, y + h / 2, AlignCenter, AlignCenter, text);
    if(state != EditStateNone) {
        canvas_set_color(canvas, ColorBlack);
    }
}

static void
    datetime_settings_view_draw_time_callback(Canvas* canvas, DateTimeSettingsViewModel* model) {
    char buffer[64];

    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 0, ROW_0_Y + 15, "Time");

    snprintf(buffer, sizeof(buffer), "%02u", model->current.hour);
    datetime_settings_view_draw_block(
        canvas, 32, ROW_0_Y, 28, ROW_0_H, FontBigNumbers, get_state(model, 0, 0), buffer);
    canvas_draw_box(canvas, 62, ROW_0_Y + ROW_0_H - 7, 2, 2);
    canvas_draw_box(canvas, 62, ROW_0_Y + ROW_0_H - 7 - 6, 2, 2);

    snprintf(buffer, sizeof(buffer), "%02u", model->current.minute);
    datetime_settings_view_draw_block(
        canvas, 66, ROW_0_Y, 28, ROW_0_H, FontBigNumbers, get_state(model, 0, 1), buffer);
    canvas_draw_box(canvas, 96, ROW_0_Y + ROW_0_H - 7, 2, 2);
    canvas_draw_box(canvas, 96, ROW_0_Y + ROW_0_H - 7 - 6, 2, 2);

    snprintf(buffer, sizeof(buffer), "%02u", model->current.second);
    datetime_settings_view_draw_block(
        canvas, 100, ROW_0_Y, 28, ROW_0_H, FontBigNumbers, get_state(model, 0, 2), buffer);
}

static void
    datetime_settings_view_draw_date_callback(Canvas* canvas, DateTimeSettingsViewModel* model) {
    char buffer[64];

    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 0, ROW_1_Y + 9, "Date");
    // Day
    snprintf(buffer, sizeof(buffer), "%02u", model->current.day);
    datetime_settings_view_draw_block(
        canvas, 44, ROW_1_Y, 17, ROW_1_H, FontPrimary, get_state(model, 1, 0), buffer);
    canvas_draw_box(canvas, 71 - 6, ROW_1_Y + ROW_1_H - 4, 2, 2);
    // Month
    snprintf(buffer, sizeof(buffer), "%02u", model->current.month);
    datetime_settings_view_draw_block(
        canvas, 71, ROW_1_Y, 17, ROW_1_H, FontPrimary, get_state(model, 1, 1), buffer);
    canvas_draw_box(canvas, 98 - 6, ROW_1_Y + ROW_1_H - 4, 2, 2);
    // Year
    snprintf(buffer, sizeof(buffer), "%04u", model->current.year);
    datetime_settings_view_draw_block(
        canvas, 98, ROW_1_Y, 30, ROW_1_H, FontPrimary, get_state(model, 1, 2), buffer);
}

static void datetime_settings_view_draw_callback(Canvas* canvas, void* _model) {
    DateTimeSettingsViewModel* model = _model;
    datetime_settings_view_draw_time_callback(canvas, model);
    datetime_settings_view_draw_date_callback(canvas, model);
}

static bool datetime_settings_view_input_navigation_callback(
    InputEvent* event,
    DateTimeSettingsViewModel* model) {
    switch(event->key) {
    case InputKeyUp:
        if(model->row > 0) model->row--;
        break;
    case InputKeyDown:
        if(model->row < ROW_COUNT - 1) model->row++;
        break;
    case InputKeyOk:
        model->editing = !model->editing;
        break;
    case InputKeyRight:
        if(model->column < COLUMN_COUNT - 1) model->column++;
        break;
    case InputKeyLeft:
        if(model->column > 0) model->column--;
        break;
    case InputKeyBack:
        if(model->editing) {
            model->editing = false;
            break;
        }
        return false;
    default:
        return false;
    }

    return true;
}

static bool datetime_settings_view_input_time_callback(
    InputEvent* event,
    DateTimeSettingsViewModel* model) {
    switch(event->key) {
    case InputKeyUp:
        switch(model->column) {
        case 0:
            model->current.hour = (model->current.hour + 1) % 24;
            break;
        case 1:
            model->current.minute = (model->current.minute + 1) % 60;
            break;
        case 2:
            model->current.second = (model->current.second + 1) % 60;
            break;
        default:
            furi_crash();
        }
        break;
    case InputKeyDown:
        switch(model->column) {
        case 0:
            model->current.hour = (model->current.hour + 23) % 24;
            break;
        case 1:
            model->current.minute = (model->current.minute + 59) % 60;
            break;
        case 2:
            model->current.second = (model->current.second + 59) % 60;
            break;
        default:
            furi_crash();
        }
        break;
    default:
        return datetime_settings_view_input_navigation_callback(event, model);
    }

    return true;
}

static bool datetime_settings_view_input_date_callback(
    InputEvent* event,
    DateTimeSettingsViewModel* model) {
    switch(event->key) {
    case InputKeyUp:
        switch(model->column) {
        case 0:
            if(model->current.day < 31) model->current.day++;
            break;
        case 1:
            if(model->current.month < 12) model->current.month++;
            break;
        case 2:
            if(model->current.year < 2099) model->current.year++;
            break;
        default:
            furi_crash();
        }
        break;
    case InputKeyDown:
        switch(model->column) {
        case 0:
            if(model->current.day > 1) model->current.day--;
            break;
        case 1:
            if(model->current.month > 1) model->current.month--;
            break;
        case 2:
            if(model->current.year > 2000) model->current.year--;
            break;
        default:
            furi_crash();
        }
        break;
    default:
        return datetime_settings_view_input_navigation_callback(event, model);
    }

    datetime_settings_view_cleanup_date(&model->current);

    return true;
}

static bool datetime_settings_view_input_callback(InputEvent* event, void* context) {
    furi_assert(context);

    DateTimeSettingsView* instance = context;
    bool consumed = false;

    with_view_model(
        instance->view,
        DateTimeSettingsViewModel * model,
        {
            if(event->type == InputTypeShort || event->type == InputTypeRepeat) {
                bool previous_editing = model->editing;
                if(model->editing) {
                    if(model->row == 0) {
                        consumed = datetime_settings_view_input_time_callback(event, model);
                    } else if(model->row == 1) {
                        consumed = datetime_settings_view_input_date_callback(event, model);
                    } else {
                        furi_crash();
                    }
                } else {
                    consumed = datetime_settings_view_input_navigation_callback(event, model);
                }

                // Switching between navigate/edit
                if(model->editing != previous_editing) {
                    if(model->editing) {
                        // stop timer to prevent mess with current date time
                        furi_event_loop_timer_stop(instance->timer);
                    } else {
                        // save date time and restart timer
                        furi_hal_rtc_set_datetime(&model->current);
                        furi_event_loop_timer_start(instance->timer, 1000);
                    }
                }
            }
        },
        true);

    return consumed;
}

static void datetime_settings_view_update_datetime(DateTimeSettingsView* instance) {
    DateTime dt;
    furi_hal_rtc_get_datetime(&dt);
    with_view_model(
        instance->view, DateTimeSettingsViewModel * model, { model->current = dt; }, true);
}

static void datetime_settings_view_timer_callback(void* context) {
    furi_assert(context);
    datetime_settings_view_update_datetime(context);
}

static void datetime_settings_view_view_enter_callback(void* context) {
    furi_assert(context);
    DateTimeSettingsView* instance = context;

    datetime_settings_view_update_datetime(instance);
    furi_event_loop_timer_start(instance->timer, 1000);
}

static void datetime_settings_view_view_exit_callback(void* context) {
    furi_assert(context);
    DateTimeSettingsView* instance = context;
    furi_event_loop_timer_stop(instance->timer);
}

DateTimeSettingsView* datetime_settings_view_alloc(FuriEventLoop* event_loop) {
    DateTimeSettingsView* instance = malloc(sizeof(DateTimeSettingsView));

    instance->timer = furi_event_loop_timer_alloc(
        event_loop,
        datetime_settings_view_timer_callback,
        FuriEventLoopTimerTypePeriodic,
        instance);
    instance->view = view_alloc();
    view_set_enter_callback(instance->view, datetime_settings_view_view_enter_callback);
    view_set_exit_callback(instance->view, datetime_settings_view_view_exit_callback);
    view_allocate_model(instance->view, ViewModelTypeLocking, sizeof(DateTimeSettingsViewModel));
    with_view_model(
        instance->view,
        DateTimeSettingsViewModel * model,
        {
            model->row = 0;
            model->column = 0;
            model->editing = false;
        },
        false);
    view_set_context(instance->view, instance);
    view_set_draw_callback(instance->view, datetime_settings_view_draw_callback);
    view_set_input_callback(instance->view, datetime_settings_view_input_callback);

    return instance;
}

void datetime_settings_view_free(DateTimeSettingsView* instance) {
    furi_assert(instance);
    furi_event_loop_timer_free(instance->timer);
    view_free(instance->view);
    free(instance);
}

View* datetime_settings_view_get_view(DateTimeSettingsView* instance) {
    furi_assert(instance);
    return instance->view;
}
