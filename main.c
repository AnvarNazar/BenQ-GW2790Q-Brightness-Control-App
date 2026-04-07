#include <gtk/gtk.h>
#include <ddcutil_c_api.h>

static DDCA_Display_Handle g_display_handle = NULL;
static int g_bus_number = 6;

static gboolean
init_ddc_display_on_bus(int bus_number, GError **error) {
    DDCA_Status rc;
    DDCA_Display_Identifier did;
    DDCA_Display_Ref dref;

    g_print("Attempting to open display on I2C bus: /dev/i2c-%d\n", bus_number);

    rc = ddca_create_busno_display_identifier(bus_number, &did);
    if (rc != 0) {
        g_set_error(error, 0, 0, "Failed to create bus identifier: %s", ddca_rc_name(rc));
        return FALSE;
    }

    rc = ddca_get_display_ref(did, &dref);
    ddca_free_display_identifier(did);

    if (rc != 0) {
        g_set_error(error, 0, 0, "Failed to get display reference: %s", ddca_rc_name(rc));
        return FALSE;
    }

    rc = ddca_open_display2(dref, FALSE, &g_display_handle);
    if (rc != 0) {
        g_set_error(error, 0, 0, "Failed to open display: %s", ddca_rc_name(rc));
        return FALSE;
    }

    g_print("Successfully opened display on bus /dev/i2c-%d\n", bus_number);
    return TRUE;
}

static void
on_brightness_changed(GtkRange *range, gpointer user_data) {
    gdouble value = gtk_range_get_value(range);

    if (!g_display_handle) {
        g_printerr("No display handle available\n");
        return;
    }

    uint8_t brightness_value = (uint8_t) value;

    g_print("Setting brightness to: %d\n", brightness_value);

    DDCA_Status rc = ddca_set_non_table_vcp_value(
        g_display_handle,
        0x10,
        0,
        brightness_value
    );

    if (rc == 0) {
        g_print("Brightness successfully set to: %d\n", brightness_value);
    } else {
        g_printerr("Failed to set brightness: %s\n", ddca_rc_name(rc));
    }
}

static void
get_current_brightness(GtkRange *scale) {
    if (!g_display_handle) {
        g_print("No display handle, using default range\n");
        return;
    }

    DDCA_Non_Table_Vcp_Value valrec;
    DDCA_Status rc = ddca_get_non_table_vcp_value(g_display_handle, 0x10, &valrec);

    if (rc == 0) {
        // BenQ returns brightness in sh (high byte) not mh
        g_print("Current brightness - mh: %d, ml: %d, sh: %d, sl: %d\n",
                valrec.mh, valrec.ml, valrec.sh, valrec.sl);

        // Use sh (high byte) for current brightness, ml for max
        uint8_t current = valrec.sh;
        uint8_t max = valrec.ml;

        gtk_range_set_range(GTK_RANGE(scale), 0, (gdouble) max);
        gtk_range_set_value(GTK_RANGE(scale), (gdouble) current);
    } else {
        g_print("Could not read current brightness: %s\n", ddca_rc_name(rc));
    }
}

static void
activate(GtkApplication *app, gpointer user_data) {
    GtkWidget *window;
    GtkWidget *box;
    GtkWidget *label;
    GtkWidget *scale;

    // Initialize DDC display
    GError *error = NULL;
    if (!init_ddc_display_on_bus(g_bus_number, &error)) {
        g_printerr("DDC initialization failed: %s\n", error->message);
        g_error_free(error);
    }

    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Brightness Control");
    gtk_window_set_default_size(GTK_WINDOW(window), 300, 100);

    box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_start(box, 20);
    gtk_widget_set_margin_end(box, 20);
    gtk_widget_set_margin_top(box, 20);
    gtk_widget_set_margin_bottom(box, 20);
    gtk_window_set_child(GTK_WINDOW(window), box);

    label = gtk_label_new("BenQ GW2790Q Brightness");
    gtk_box_append(GTK_BOX(box), label);

    scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
    gtk_range_set_value(GTK_RANGE(scale), 50);
    gtk_box_append(GTK_BOX(box), scale);

    get_current_brightness(GTK_RANGE(scale));

    g_signal_connect(scale, "value-changed", G_CALLBACK(on_brightness_changed), NULL);

    gtk_window_present(GTK_WINDOW(window));
}

static void
cleanup_ddc(void) {
    if (g_display_handle) {
        ddca_close_display(g_display_handle);
        g_display_handle = NULL;
    }
}

int
main(int argc, char **argv) {
    GtkApplication *app;
    int status;

    app = gtk_application_new("com.parachathan.brightness-control", G_APPLICATION_FLAGS_NONE);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    status = g_application_run(G_APPLICATION(app), argc, argv);

    cleanup_ddc();
    g_object_unref(app);

    return status;
}
