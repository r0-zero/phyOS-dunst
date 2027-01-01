#include "../src/settings.h"
#include "../src/option_parser.h"
#include "../src/settings_data.h"
#include "../src/rules.h"
#include "../src/notification.h"

#include "greatest.h"

extern const char *base;

// In this suite a few dunstrc's are tested to see if the settings code works
// This file is called setting.c, since the name settings.c caused issues.

char *config_path;

TEST test_dunstrc_markup(void) {
        config_path = g_strconcat(base, "/data/dunstrc.markup", NULL);
        load_settings(config_path);

        ASSERT_STR_EQ(settings.font, "Monospace 8");


        const char *e_format = "<b>%s</b>\\n%b"; // escape the \n since it would otherwise result in the newline character
        const struct rule * r = get_rule("global");
        const char *got_format = r->format;
        ASSERT_STR_EQ(e_format, got_format);
        ASSERT(settings.indicate_hidden);

        g_free(config_path);
        PASS();
}

TEST test_dunstrc_nomarkup(void) {
        config_path = g_strconcat(base, "/data/dunstrc.nomarkup", NULL);
        load_settings(config_path);

        ASSERT_STR_EQ(settings.font, "Monospace 8");


        const char *e_format = "<b>%s</b>\\n<i>%b</i>"; // escape the \n since it would otherwise result in the newline character
        const struct rule * r = get_rule("global");
        const char *got_format = r->format;
        ASSERT_STR_EQ(e_format, got_format);
        ASSERT(settings.indicate_hidden);

        g_free(config_path);
        PASS();
}

// Layout keys in a rule section go to the rule, in [global] to the settings
TEST test_dunstrc_rule_layout(void) {
        config_path = g_strconcat(base, "/data/dunstrc.rule_layout", NULL);
        load_settings(config_path);

        ASSERT_EQ(settings.width.min, 300);
        ASSERT_EQ(settings.width.max, 380);
        ASSERT_EQ(settings.padding, 16);
        ASSERT_EQ(settings.h_padding, 20);
        ASSERT_EQ(settings.progress_bar_height, 4);

        const struct rule *g = get_rule("global");
        if (g) {
                ASSERT_EQ(g->padding, -1);
                ASSERT_EQ(g->width.min, -1);
        }

        const struct rule *r = get_rule("lane-gauge");
        ASSERT(r);
        ASSERT_EQ(r->width.min, 200);
        ASSERT_EQ(r->width.max, 380);
        ASSERT_EQ(r->padding, 8);
        ASSERT_EQ(r->h_padding, 14);
        ASSERT_EQ(r->progress_bar_height, 3);
        ASSERT_EQ(r->progress_bar_min_width, 0);
        ASSERT_EQ(r->progress_bar_max_width, 172);

        struct notification *n = notification_create();
        n->appname = g_strdup("gauge");
        rule_apply_all(n);
        ASSERT_EQ(n->width_min, 200);
        ASSERT_EQ(n->width_max, 380);
        ASSERT_EQ(n->padding, 8);
        ASSERT_EQ(n->progress_bar_min_width, 0);
        notification_unref(n);

        n = notification_create();
        n->appname = g_strdup("other");
        rule_apply_all(n);
        ASSERT_EQ(n->padding, -1);
        ASSERT_EQ(n->width_min, -1);
        notification_unref(n);

        g_free(config_path);
        PASS();
}

// Test if the defaults in code and in dunstrc match
TEST test_dunstrc_defaults(void) {
        struct settings s_default;
        struct settings s_dunstrc;

        config_path = g_strconcat(base, "/data/dunstrc.default", NULL);
        set_defaults();
        s_default = settings;

        load_settings(config_path);
        s_dunstrc = settings;

        ASSERT_EQ(s_default.corner_radius, s_dunstrc.corner_radius);
        char message[500];

        for (int i = 0; i < G_N_ELEMENTS(allowed_settings); i++) {
                if (!allowed_settings[i].value) {
                        continue; // it's a rule, that's harder to test
                }
                if (allowed_settings[i].different_default) {
                        continue; // Skip testing, since it's an intended difference.
                }
                size_t offset = (char*)allowed_settings[i].value - (char*)&settings;
                enum setting_type type = allowed_settings[i].type;
                snprintf(message, 500, "The default of setting %s does not match. Different defaults are set in code and dunstrc"
                                , allowed_settings[i].name);
                switch (type) {
                        case TYPE_CUSTOM:
                                if (allowed_settings[i].parser == string_parse_bool) {
                                        {
                                                bool a = *(bool*) ((char*) &s_default + offset);
                                                bool b = *(bool*) ((char*) &s_dunstrc + offset);
                                                ASSERT_EQm(message, a, b);
                                        }
                                        break;
                                } // else fall through
                        case TYPE_TIME:
                        case TYPE_INT:;
                                        {
                                                int a = *(int*) ((char*) &s_default + offset);
                                                int b = *(int*) ((char*) &s_dunstrc + offset);
                                                ASSERT_EQm(message, a, b);
                                        }
                                      break;
                        case TYPE_DOUBLE:
                        case TYPE_STRING:
                        case TYPE_PATH:
                        case TYPE_LIST:
                        case TYPE_LENGTH:
                                      break; // TODO implement these checks as well
                        default:
                                      printf("Type unknown %s:%d\n", __FILE__, __LINE__);
                }
                /* printf("%zu\n", offset); */
        }

        g_free(config_path);
        PASS();
}

SUITE(suite_setting) {
        RUN_TEST(test_dunstrc_markup);
        RUN_TEST(test_dunstrc_nomarkup);
        RUN_TEST(test_dunstrc_rule_layout);
        RUN_TEST(test_dunstrc_defaults);
}
