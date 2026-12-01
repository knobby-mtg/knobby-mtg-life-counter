#include "ui_player_menu.h"
#include "damage_log.h"
#include "game.h"
#include "rename.h"
#include "settings.h"
#include "storage.h"
#include "ui_1p.h"

// ---------- screens ----------
enum { PLAYER_SETTINGS_PAGE_COUNT = 2 };

lv_obj_t *screen_player_menu = NULL;
lv_obj_t *screen_player_all_damage = NULL;
lv_obj_t *screen_player_partner_menu = NULL;
lv_obj_t *screen_counter_menu = NULL;
lv_obj_t *screen_counter_edit = NULL;
lv_obj_t *screen_eliminated_player_menu = NULL;
lv_obj_t *screen_player_color_menu = NULL;
lv_obj_t *screen_player_color_picker = NULL;
lv_obj_t *player_settings_pages[PLAYER_SETTINGS_PAGE_COUNT] = {NULL, NULL};

// ---------- widgets ----------
static lv_obj_t *label_all_damage_title = NULL;
static lv_obj_t *label_all_damage_value = NULL;
static lv_obj_t *label_all_damage_hint = NULL;
static lv_obj_t *cb_include_myself = NULL;
static lv_obj_t *label_partner_title = NULL;
static lv_obj_t *cb_enable_partner = NULL;
static lv_obj_t *label_counter_edit_title = NULL;
static lv_obj_t *label_counter_edit_value = NULL;
static lv_obj_t *label_counter_edit_hint = NULL;
static lv_obj_t *label_counter_edit_icon = NULL;
static lv_obj_t *label_counter_edit_delta = NULL;

// ---------- forward declarations ----------
static void open_all_damage_screen(void);
static void open_player_partner_menu(void);
static void open_counter_edit_screen(counter_type_t type);

// ---------- refresh ----------
void refresh_all_damage_ui(void) {
  char buf[32];

  if (label_all_damage_title != NULL) {
    bool include_myself = false;
    if (cb_include_myself != NULL) {
      include_myself = lv_obj_has_state(cb_include_myself, LV_STATE_CHECKED);
    }
    lv_label_set_text(label_all_damage_title, include_myself ? "All players" : "All opponents");
  }

  if (label_all_damage_value != NULL) {
    snprintf(buf, sizeof(buf), "Damage: %d", all_damage_value);
    lv_label_set_text(label_all_damage_value, buf);
  }
}

void refresh_counter_edit_ui(void) {
  char title_buf[48];
  char value_buf[16];
  const counter_definition_t *definition =
      get_counter_definition(counter_edit_type);

  if (definition == NULL)
    return;

  if (label_counter_edit_icon != NULL) {
    const lv_font_t *icon_font = (counter_edit_type == COUNTER_TYPE_POISON)
                                     ? &mana_poison_icon_bold_16
                                     : &mana_counter_icons_16;
    lv_label_set_text(label_counter_edit_icon,
                      definition->icon_text ? definition->icon_text : "");
    lv_obj_set_style_text_font(label_counter_edit_icon, icon_font, 0);
  }

  if (label_counter_edit_title != NULL) {
    snprintf(title_buf, sizeof(title_buf), "%s\n%s", player_names[menu_player],
             definition->display_name);
    lv_label_set_text(label_counter_edit_title, title_buf);
  }

  if (label_counter_edit_value != NULL) {
    snprintf(value_buf, sizeof(value_buf), "%d", counter_edit_value);
    lv_label_set_text(label_counter_edit_value, value_buf);
  }

  if (label_counter_edit_delta != NULL) {
    int delta = counter_edit_pending_delta();

    if (delta != 0) {
      /* Undialed knob delta, annotated above the (already-updated) count:
         life-screen colors, green up, red down. */
      snprintf(value_buf, sizeof(value_buf), "%+d", delta);
      lv_label_set_text(label_counter_edit_delta, value_buf);
      lv_obj_set_style_text_color(label_counter_edit_delta,
                                  (delta > 0) ? lv_color_hex(0x06D6A0)
                                              : lv_color_hex(0xFF1744),
                                  0);
      lv_obj_clear_flag(label_counter_edit_delta, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(label_counter_edit_delta, LV_OBJ_FLAG_HIDDEN);
    }
  }
}

// ---------- navigation ----------
void open_player_menu(int player_index) {
  menu_player = player_index;
  load_screen_if_needed(screen_player_menu);
}

void open_player_settings_page(int page) {
  if (page < 1 || page > PLAYER_SETTINGS_PAGE_COUNT)
    return;
  load_screen_if_needed(player_settings_pages[page - 1]);
}

bool player_settings_knob_page(int dir) {
  int next_page;
  int i;

  for (i = 0; i < PLAYER_SETTINGS_PAGE_COUNT; i++) {
    if (lv_scr_act() == player_settings_pages[i]) {
      next_page =
          (i + (dir < 0 ? PLAYER_SETTINGS_PAGE_COUNT - 1 : 1)) %
          PLAYER_SETTINGS_PAGE_COUNT;
      open_player_settings_page(next_page + 1);
      return true;
    }
  }
  return false;
}

bool player_settings_handle_back(lv_obj_t *screen) {
  if (screen == player_settings_pages[0] ||
      screen == player_settings_pages[1]) {
    open_player_menu(menu_player);
    return true;
  }
  if (screen == screen_player_name) {
    open_player_settings_page(1);
    return true;
  }
  if (screen == screen_player_partner_menu) {
    open_player_settings_page(2);
    return true;
  }
  if (screen == screen_player_color_picker) {
    open_player_settings_page(1);
    return true;
  }
  return false;
}

void refresh_counter_menu_ui(void) {
  lv_obj_t *partner_btn;
  lv_obj_t *icon;
  lv_obj_t *label;
  bool enabled;
  lv_color_t text_color;

  if (screen_counter_menu == NULL)
    return;

  partner_btn = lv_obj_get_child(screen_counter_menu, 1);
  if (partner_btn == NULL)
    return;

  enabled = counter_type_available_for_player(
      menu_player, COUNTER_TYPE_PARTNER_TAX);
  text_color = enabled ? lv_color_white() : lv_color_hex(0x555555);
  lv_obj_set_style_bg_color(partner_btn,
                            enabled ? lv_color_hex(0x1A1A2E)
                                    : lv_color_hex(0x111111),
                            0);
  lv_obj_set_style_bg_opa(partner_btn, enabled ? LV_OPA_COVER : LV_OPA_60, 0);
  if (enabled)
    lv_obj_add_flag(partner_btn, LV_OBJ_FLAG_CLICKABLE);
  else
    lv_obj_clear_flag(partner_btn, LV_OBJ_FLAG_CLICKABLE);

  icon = lv_obj_get_child(partner_btn, 0);
  label = lv_obj_get_child(partner_btn, 1);
  if (icon != NULL)
    lv_obj_set_style_text_color(icon, text_color, 0);
  if (label != NULL)
    lv_obj_set_style_text_color(label, text_color, 0);
}

void open_counter_menu(void) {
  refresh_counter_menu_ui();
  load_screen_if_needed(screen_counter_menu);
}

static void open_all_damage_screen(void) {
  all_damage_value = 0;
  if (cb_include_myself != NULL) {
    char cb_buf[64];
    snprintf(cb_buf, sizeof(cb_buf), "Include myself (%s)", player_names[menu_player]);
    lv_checkbox_set_text(cb_include_myself, cb_buf);
    lv_obj_clear_state(cb_include_myself, LV_STATE_CHECKED);
  }
  refresh_all_damage_ui();
  load_screen_if_needed(screen_player_all_damage);
}

void refresh_player_partner_menu_ui(void) {
  if (menu_player < 0 || menu_player >= MAX_DISPLAY_PLAYERS)
    return;

  if (label_partner_title != NULL)
    lv_label_set_text(label_partner_title, player_names[menu_player]);
  if (cb_enable_partner != NULL) {
    if (player_has_partner[menu_player])
      lv_obj_add_state(cb_enable_partner, LV_STATE_CHECKED);
    else
      lv_obj_clear_state(cb_enable_partner, LV_STATE_CHECKED);
  }
}

static void open_player_partner_menu(void) {
  if (menu_player < 0 || menu_player >= MAX_DISPLAY_PLAYERS)
    return;
  refresh_player_partner_menu_ui();
  load_screen_if_needed(screen_player_partner_menu);
}

static void open_counter_edit_screen(counter_type_t type) {
  begin_counter_edit(menu_player, type);
  refresh_counter_edit_ui();
  load_screen_if_needed(screen_counter_edit);
}

// ---------- events ----------
static void event_menu_rename(lv_event_t *e) {
  (void)e;
  open_rename_screen();
}

static void event_menu_rename_all(lv_event_t *e) {
  (void)e;
  open_rename_all_screen();
  lv_indev_wait_release(lv_indev_get_act());
}

static void event_menu_cmd_damage(lv_event_t *e) {
  (void)e;
  prepare_cmd_damage_for_player(menu_player);
  open_select_screen();
}

static void event_menu_partner_toggle(lv_event_t *e) {
  (void)e;
  open_player_partner_menu();
}

static void event_player_settings_more(lv_event_t *e) {
  (void)e;
  player_settings_knob_page(1);
}

static void event_menu_all_damage(lv_event_t *e) {
  (void)e;
  open_all_damage_screen();
}

static void event_menu_counters(lv_event_t *e) {
  (void)e;
  open_counter_menu();
}

static void event_eliminated_undo(lv_event_t *e) {
  (void)e;
  if (elimination_action_available(menu_player)) {
    undo_elimination_action(menu_player);
  } else {
    manual_uneliminate_player(menu_player);
  }
  back_to_main();
}

static void event_menu_eliminate(lv_event_t *e) {
  (void)e;
  manual_eliminate_player(menu_player);
  back_to_main();
  lv_indev_wait_release(lv_indev_get_act());
}

static void event_counter_commander_tax(lv_event_t *e) {
  (void)e;
  open_counter_edit_screen(COUNTER_TYPE_COMMANDER_TAX);
}

static void event_counter_partner_tax(lv_event_t *e) {
  (void)e;
  if (!counter_type_available_for_player(menu_player,
                                         COUNTER_TYPE_PARTNER_TAX))
    return;
  open_counter_edit_screen(COUNTER_TYPE_PARTNER_TAX);
}

static void event_counter_poison(lv_event_t *e) {
  (void)e;
  open_counter_edit_screen(COUNTER_TYPE_POISON);
}

static void event_counter_experience(lv_event_t *e) {
  (void)e;
  open_counter_edit_screen(COUNTER_TYPE_EXPERIENCE);
}

static void event_all_damage_apply(lv_event_t *e) {
  int i;
  bool include_myself = false;

  if (cb_include_myself != NULL) {
    include_myself = lv_obj_has_state(cb_include_myself, LV_STATE_CHECKED);
  }

  (void)e;
  for (i = 0; i < nvs_get_players_to_track(); i++) {
    if (i == menu_player && !include_myself) {
      continue;
    }
    apply_life_delta(i, -all_damage_value);
  }

  refresh_player_ui();
  back_to_main();
}

static void event_checkbox_toggle(lv_event_t *e) {
  (void)e;
  refresh_all_damage_ui();
}

static void event_counter_apply(lv_event_t *e) {
  (void)e;
  apply_counter_edit();
  refresh_counter_edit_ui();
  refresh_player_ui();
  back_to_main();
}

static void event_partner_apply(lv_event_t *e) {
  int i;
  bool has_partner;

  (void)e;
  if (menu_player < 0 || menu_player >= MAX_DISPLAY_PLAYERS)
    return;

  has_partner = cb_enable_partner != NULL &&
                lv_obj_has_state(cb_enable_partner, LV_STATE_CHECKED);
  player_has_partner[menu_player] = has_partner;
  for (i = 0; i < MAX_DISPLAY_PLAYERS; i++) {
    bool was_eliminated = player_eliminated[i];
    check_player_elimination(i);
    if (i != menu_player && was_eliminated != player_eliminated[i])
      net_sync_commit_player(i);
  }
  net_sync_commit_player(menu_player);
  refresh_player_ui();
  refresh_select_ui();
  refresh_counter_menu_ui();
  back_to_main();
}

// ---------- per-player color ----------
static lv_obj_t *color_picker_swatch = NULL;
static lv_obj_t *color_picker_name_label = NULL;
static lv_obj_t *color_picker_title_label = NULL;
static int color_picker_index = 0;

static void event_menu_player_settings(lv_event_t *e) {
  (void)e;
  open_player_settings_page(1);
}

static void event_color_default(lv_event_t *e) {
  (void)e;
  if (menu_player < 0 || menu_player >= MAX_DISPLAY_PLAYERS)
    return;
  player_has_override[menu_player] = false;
  player_life_color[menu_player] = false;
  refresh_player_ui();
  back_to_main();
}

static void event_color_life(lv_event_t *e) {
  (void)e;
  if (menu_player < 0 || menu_player >= MAX_DISPLAY_PLAYERS)
    return;
  player_has_override[menu_player] = true;
  player_life_color[menu_player] = true;
  refresh_player_ui();
  back_to_main();
}

static void event_color_custom(lv_event_t *e) {
  char title_buf[32];
  (void)e;
  if (menu_player < 0 || menu_player >= MAX_DISPLAY_PLAYERS)
    return;
  color_picker_index = player_color_index[menu_player];
  if (color_picker_title_label != NULL) {
    snprintf(title_buf, sizeof(title_buf), "%s\nColor",
             player_names[menu_player]);
    lv_label_set_text(color_picker_title_label, title_buf);
  }
  if (color_picker_swatch != NULL)
    lv_obj_set_style_bg_color(
        color_picker_swatch,
        get_custom_color_vib(color_picker_index, LIFE_VIB_MID), 0);
  if (color_picker_name_label != NULL)
    lv_label_set_text(color_picker_name_label,
                      get_custom_color_name(color_picker_index));
  load_screen_if_needed(screen_player_color_picker);
}

void change_player_color(int delta) {
  color_picker_index += delta;
  if (color_picker_index < 0)
    color_picker_index = CUSTOM_COLOR_COUNT - 1;
  if (color_picker_index >= CUSTOM_COLOR_COUNT)
    color_picker_index = 0;

  if (color_picker_swatch != NULL)
    lv_obj_set_style_bg_color(
        color_picker_swatch,
        get_custom_color_vib(color_picker_index, LIFE_VIB_MID), 0);
  if (color_picker_name_label != NULL)
    lv_label_set_text(color_picker_name_label,
                      get_custom_color_name(color_picker_index));
}

void commit_player_color(void) {
  if (menu_player < 0 || menu_player >= MAX_DISPLAY_PLAYERS)
    return;
  player_has_override[menu_player] = true;
  player_color_index[menu_player] = color_picker_index;
  player_life_color[menu_player] = false;
  refresh_player_ui();
}

static void event_color_apply(lv_event_t *e) {
  (void)e;
  commit_player_color();
  back_to_main();
}

// ---------- screen builders ----------
void build_player_menu_screen(void) {
  quad_item_t items[4] = {
      {"Player\nSettings", event_menu_player_settings, true, LV_EVENT_CLICKED},
      {"Commander\nDamage", event_menu_cmd_damage, true, LV_EVENT_SHORT_CLICKED},
      {"All\nDamage", event_menu_all_damage, true, LV_EVENT_CLICKED},
      {"Counters", event_menu_counters, true, LV_EVENT_SHORT_CLICKED},
  };
  lv_obj_t *counters_btn;

  build_quad_screen(&screen_player_menu, items);

  /* Long-press Counters to manually eliminate */
  counters_btn = lv_obj_get_child(screen_player_menu, 3);
  lv_obj_add_event_cb(counters_btn, event_menu_eliminate, LV_EVENT_LONG_PRESSED,
                      NULL);
}

void build_eliminated_player_menu_screen(void) {
  screen_eliminated_player_menu = lv_obj_create(NULL);
  lv_obj_set_size(screen_eliminated_player_menu, 360, 360);
  lv_obj_set_style_bg_color(screen_eliminated_player_menu, lv_color_black(), 0);
  lv_obj_set_style_border_width(screen_eliminated_player_menu, 0, 0);
  lv_obj_set_scrollbar_mode(screen_eliminated_player_menu,
                            LV_SCROLLBAR_MODE_OFF);

  lv_obj_t *title = lv_label_create(screen_eliminated_player_menu);
  lv_label_set_text(title, "Undo elimination");
  lv_obj_set_style_text_color(title, lv_color_white(), 0);
  lv_obj_set_style_text_font(title, &lv_font_montserrat_22, 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 40);

  lv_obj_t *hint = lv_label_create(screen_eliminated_player_menu);
  lv_label_set_text(hint, "Restore the action that eliminated this player");
  lv_obj_set_style_text_color(hint, lv_color_hex(0x7A7A7A), 0);
  lv_obj_set_style_text_font(hint, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(hint, LV_ALIGN_CENTER, 0, 0);

  lv_obj_t *btn = make_button(screen_eliminated_player_menu, "Undo", 120, 46,
                              event_eliminated_undo);
  lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -46);
}

void build_player_partner_menu_screen(void) {
  lv_obj_t *btn;

  screen_player_partner_menu = lv_obj_create(NULL);
  lv_obj_set_size(screen_player_partner_menu, 360, 360);
  lv_obj_set_style_bg_color(screen_player_partner_menu, lv_color_black(), 0);
  lv_obj_set_style_border_width(screen_player_partner_menu, 0, 0);
  lv_obj_set_scrollbar_mode(screen_player_partner_menu, LV_SCROLLBAR_MODE_OFF);

  label_partner_title = lv_label_create(screen_player_partner_menu);
  lv_label_set_text(label_partner_title, "P1");
  lv_obj_set_style_text_color(label_partner_title, lv_color_white(), 0);
  lv_obj_set_style_text_font(label_partner_title, &lv_font_montserrat_22, 0);
  lv_obj_align(label_partner_title, LV_ALIGN_TOP_MID, 0, 30);

  cb_enable_partner = lv_checkbox_create(screen_player_partner_menu);
  lv_checkbox_set_text(cb_enable_partner, "Enable Partner Commander");
  lv_obj_set_style_text_color(cb_enable_partner, lv_color_white(), 0);
  lv_obj_set_style_text_font(cb_enable_partner, &lv_font_montserrat_16, 0);
  lv_obj_set_style_width(cb_enable_partner, 28, LV_PART_INDICATOR);
  lv_obj_set_style_height(cb_enable_partner, 28, LV_PART_INDICATOR);
  lv_obj_set_style_text_font(cb_enable_partner, &lv_font_montserrat_16,
                             LV_PART_INDICATOR);
  lv_obj_set_style_pad_all(cb_enable_partner, 10, 0);
  lv_obj_set_style_pad_column(cb_enable_partner, 12, 0);
  lv_obj_align(cb_enable_partner, LV_ALIGN_CENTER, 0, 35);

  btn = make_button(screen_player_partner_menu, "Apply", 120, 46,
                    event_partner_apply);
  lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -35);
}

void build_counter_menu_screen(void) {
  int i;
  static const counter_type_t types[4] = {
      COUNTER_TYPE_COMMANDER_TAX,
      COUNTER_TYPE_PARTNER_TAX,
      COUNTER_TYPE_POISON,
      COUNTER_TYPE_EXPERIENCE,
  };
  lv_event_cb_t const cbs[4] = {
      event_counter_commander_tax,
      event_counter_partner_tax,
      event_counter_poison,
      event_counter_experience,
  };
  quad_item_t items[4] = {{0}};

  for (i = 0; i < 4; i++) {
    const counter_definition_t *def = get_counter_definition(types[i]);
    items[i].label = def->menu_label;
    items[i].cb = cbs[i];
    items[i].enabled = true;
    items[i].event = LV_EVENT_CLICKED;
    items[i].icon = def->icon_text;
    items[i].icon_font = (types[i] == COUNTER_TYPE_POISON)
                             ? &mana_poison_icon_bold_16
                             : &mana_counter_icons_16;
  }

  build_quad_screen(&screen_counter_menu, items);
}

void build_all_damage_screen(void) {
  screen_player_all_damage = lv_obj_create(NULL);
  lv_obj_set_size(screen_player_all_damage, 360, 360);
  lv_obj_set_style_bg_color(screen_player_all_damage, lv_color_black(), 0);
  lv_obj_set_style_border_width(screen_player_all_damage, 0, 0);
  lv_obj_set_scrollbar_mode(screen_player_all_damage, LV_SCROLLBAR_MODE_OFF);

  label_all_damage_title = lv_label_create(screen_player_all_damage);
  lv_obj_set_style_text_color(label_all_damage_title, lv_color_white(), 0);
  lv_obj_set_style_text_font(label_all_damage_title, &lv_font_montserrat_22, 0);
  lv_obj_align(label_all_damage_title, LV_ALIGN_TOP_MID, 0, 26);

  label_all_damage_value = lv_label_create(screen_player_all_damage);
  lv_obj_set_style_text_color(label_all_damage_value, lv_color_white(), 0);
  lv_obj_set_style_text_font(label_all_damage_value, &lv_font_montserrat_32, 0);
  lv_obj_align(label_all_damage_value, LV_ALIGN_CENTER, 0, -25);

  label_all_damage_hint = lv_label_create(screen_player_all_damage);
  lv_label_set_text(label_all_damage_hint, "Turn knob, then apply");
  lv_obj_set_style_text_color(label_all_damage_hint, lv_color_hex(0x7A7A7A), 0);
  lv_obj_set_style_text_font(label_all_damage_hint, &lv_font_montserrat_14, 0);
  lv_obj_align(label_all_damage_hint, LV_ALIGN_CENTER, 0, 15);

  cb_include_myself = lv_checkbox_create(screen_player_all_damage);
  lv_checkbox_set_text(cb_include_myself, "Include myself");
  lv_obj_set_style_text_color(cb_include_myself, lv_color_white(), 0);
  lv_obj_set_style_text_font(cb_include_myself, &lv_font_montserrat_16, 0);
  
  // Make the checkbox box larger
  lv_obj_set_style_width(cb_include_myself, 28, LV_PART_INDICATOR);
  lv_obj_set_style_height(cb_include_myself, 28, LV_PART_INDICATOR);
  lv_obj_set_style_text_font(cb_include_myself, &lv_font_montserrat_16, LV_PART_INDICATOR);
  
  // Increase click target area by adding padding
  lv_obj_set_style_pad_all(cb_include_myself, 10, 0);
  lv_obj_set_style_pad_column(cb_include_myself, 12, 0); // gap between box and text
  
  lv_obj_align(cb_include_myself, LV_ALIGN_CENTER, 0, 55);
  lv_obj_add_event_cb(cb_include_myself, event_checkbox_toggle, LV_EVENT_VALUE_CHANGED, NULL);

  lv_obj_t *btn = make_button(screen_player_all_damage, "Apply", 120, 46,
                              event_all_damage_apply);
  lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -35);
}

void build_counter_edit_screen(void) {
  lv_obj_t *btn;

  screen_counter_edit = lv_obj_create(NULL);
  lv_obj_set_size(screen_counter_edit, 360, 360);
  lv_obj_set_style_bg_color(screen_counter_edit, lv_color_black(), 0);
  lv_obj_set_style_border_width(screen_counter_edit, 0, 0);
  lv_obj_set_scrollbar_mode(screen_counter_edit, LV_SCROLLBAR_MODE_OFF);

  label_counter_edit_icon = lv_label_create(screen_counter_edit);
  lv_label_set_text(label_counter_edit_icon, "");
  lv_obj_set_style_text_color(label_counter_edit_icon, lv_color_white(), 0);
  lv_obj_set_style_text_font(label_counter_edit_icon, &mana_counter_icons_16,
                             0);
  lv_obj_align(label_counter_edit_icon, LV_ALIGN_TOP_MID, 0, 12);

  label_counter_edit_title = lv_label_create(screen_counter_edit);
  lv_label_set_text(label_counter_edit_title, "P1\nCommander Tax");
  lv_obj_set_style_text_color(label_counter_edit_title, lv_color_white(), 0);
  lv_obj_set_style_text_font(label_counter_edit_title, &lv_font_montserrat_22,
                             0);
  lv_obj_set_style_text_align(label_counter_edit_title, LV_TEXT_ALIGN_CENTER,
                              0);
  lv_obj_align(label_counter_edit_title, LV_ALIGN_TOP_MID, 0, 42);

  label_counter_edit_value = lv_label_create(screen_counter_edit);
  lv_label_set_text(label_counter_edit_value, "0");
  lv_obj_set_style_text_color(label_counter_edit_value, lv_color_white(), 0);
  lv_obj_set_style_text_font(label_counter_edit_value, &lv_font_montserrat_32,
                             0);
  lv_obj_align(label_counter_edit_value, LV_ALIGN_CENTER, 0, -4);

  label_counter_edit_hint = lv_label_create(screen_counter_edit);
  lv_label_set_text(label_counter_edit_hint, "Turn knob, then apply");
  lv_obj_set_style_text_color(label_counter_edit_hint, lv_color_hex(0x7A7A7A),
                              0);
  lv_obj_set_style_text_font(label_counter_edit_hint, &lv_font_montserrat_14,
                             0);
  lv_obj_align(label_counter_edit_hint, LV_ALIGN_CENTER, 0, 34);

  /* Pending knob delta, annotated above the running count */
  label_counter_edit_delta = lv_label_create(screen_counter_edit);
  lv_label_set_text(label_counter_edit_delta, "");
  lv_obj_set_style_text_color(label_counter_edit_delta, lv_color_white(), 0);
  lv_obj_set_style_text_font(label_counter_edit_delta, &lv_font_montserrat_32,
                             0);
  lv_obj_align(label_counter_edit_delta, LV_ALIGN_CENTER, 0, -44);
  lv_obj_add_flag(label_counter_edit_delta, LV_OBJ_FLAG_HIDDEN);

  btn = make_button(screen_counter_edit, "Apply", 120, 46, event_counter_apply);
  lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -46);
}

void build_player_settings_menu_screen(void) {
  quad_item_t page_1_items[4] = {
      {"Rename", event_menu_rename, true, LV_EVENT_SHORT_CLICKED},
      {"Life\nColor", event_color_life, true, LV_EVENT_CLICKED},
      {"Custom\nColor", event_color_custom, true, LV_EVENT_CLICKED},
      {"More", event_player_settings_more, true, LV_EVENT_CLICKED},
  };
  quad_item_t page_2_items[4] = {
      {"Partner\nCommander", event_menu_partner_toggle, true, LV_EVENT_CLICKED},
      {"Default\nSettings", event_color_default, true, LV_EVENT_CLICKED},
      {"", NULL, false, LV_EVENT_CLICKED},
      {"More", event_player_settings_more, true, LV_EVENT_CLICKED},
  };
  build_quad_screen(&screen_player_color_menu, page_1_items);
  player_settings_pages[0] = screen_player_color_menu;
  build_quad_screen(&player_settings_pages[1], page_2_items);

  /* Long-press Rename to rename all players sequentially */
  lv_obj_t *name_btn = lv_obj_get_child(screen_player_color_menu, 0);
  lv_obj_add_event_cb(name_btn, event_menu_rename_all, LV_EVENT_LONG_PRESSED,
                      NULL);
}

void build_player_color_picker_screen(void) {
  lv_obj_t *hint;

  screen_player_color_picker = lv_obj_create(NULL);
  lv_obj_set_size(screen_player_color_picker, 360, 360);
  lv_obj_set_style_bg_color(screen_player_color_picker, lv_color_black(), 0);
  lv_obj_set_style_border_width(screen_player_color_picker, 0, 0);
  lv_obj_set_scrollbar_mode(screen_player_color_picker, LV_SCROLLBAR_MODE_OFF);

  color_picker_title_label = lv_label_create(screen_player_color_picker);
  lv_label_set_text(color_picker_title_label, "Color");
  lv_obj_set_style_text_color(color_picker_title_label, lv_color_white(), 0);
  lv_obj_set_style_text_font(color_picker_title_label, &lv_font_montserrat_22,
                             0);
  lv_obj_set_style_text_align(color_picker_title_label, LV_TEXT_ALIGN_CENTER,
                              0);
  lv_obj_align(color_picker_title_label, LV_ALIGN_TOP_MID, 0, 20);

  color_picker_swatch = lv_obj_create(screen_player_color_picker);
  lv_obj_remove_style_all(color_picker_swatch);
  lv_obj_set_size(color_picker_swatch, 120, 120);
  lv_obj_align(color_picker_swatch, LV_ALIGN_CENTER, 0, -15);
  lv_obj_set_style_radius(color_picker_swatch, 12, 0);
  lv_obj_set_style_bg_opa(color_picker_swatch, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(color_picker_swatch,
                            get_custom_color_vib(0, LIFE_VIB_MID), 0);
  lv_obj_clear_flag(color_picker_swatch,
                    LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

  color_picker_name_label = lv_label_create(screen_player_color_picker);
  lv_label_set_text(color_picker_name_label, get_custom_color_name(0));
  lv_obj_set_style_text_color(color_picker_name_label, lv_color_white(), 0);
  lv_obj_set_style_text_font(color_picker_name_label, &lv_font_montserrat_16,
                             0);
  lv_obj_align(color_picker_name_label, LV_ALIGN_CENTER, 0, 54);

  hint = lv_label_create(screen_player_color_picker);
  lv_label_set_text(hint, "Turn knob, then apply");
  lv_obj_set_style_text_color(hint, lv_color_hex(0x7A7A7A), 0);
  lv_obj_set_style_text_font(hint, &lv_font_montserrat_14, 0);
  lv_obj_align(hint, LV_ALIGN_CENTER, 0, 73);

  lv_obj_t *btn = make_button(screen_player_color_picker, "Apply", 120, 46,
                              event_color_apply);
  lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -46);
}
