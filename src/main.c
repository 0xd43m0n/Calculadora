#include <gtk/gtk.h>

#include "calc_core.h"

static Calc state;
static GtkWidget *entry;

static void on_click(GtkButton *button, gpointer data) {
    (void)data;
    const gchar *label = gtk_button_get_label(button);
    char key = label[0];
    if (g_strcmp0(label, "⌫") == 0) key = 'B';
    else if (g_strcmp0(label, "±") == 0) key = 'N';
    calc_press(&state, key);
    gtk_entry_set_text(GTK_ENTRY(entry), calc_display(&state));
}

static gboolean on_key(GtkWidget *w, GdkEventKey *ev, gpointer data) {
    (void)w; (void)data;
    char key = 0;
    switch (ev->keyval) {
    case GDK_KEY_Return: case GDK_KEY_KP_Enter: key = '='; break;
    case GDK_KEY_BackSpace: key = 'B'; break;
    case GDK_KEY_Escape: key = 'C'; break;
    case GDK_KEY_KP_Add: key = '+'; break;
    case GDK_KEY_KP_Subtract: key = '-'; break;
    case GDK_KEY_KP_Multiply: key = 'x'; break;
    case GDK_KEY_KP_Divide: key = '/'; break;
    case GDK_KEY_KP_Decimal: key = '.'; break;
    default:
        if (ev->keyval >= GDK_KEY_KP_0 && ev->keyval <= GDK_KEY_KP_9)
            key = '0' + (ev->keyval - GDK_KEY_KP_0);
        else if (ev->keyval < 128 && strchr("0123456789.,+-*x/=%", ev->keyval))
            key = (char)ev->keyval;
    }
    if (!key) return FALSE;
    calc_press(&state, key);
    gtk_entry_set_text(GTK_ENTRY(entry), calc_display(&state));
    return TRUE;
}

typedef struct { const char *label; int col, row, w; } Btn;

static void activate(GtkApplication *app, gpointer user_data) {
    (void)user_data;
    calc_init(&state);

    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Calculadora");
    gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);
    gtk_window_set_default_size(GTK_WINDOW(window), 260, 300);
    gtk_container_set_border_width(GTK_CONTAINER(window), 10);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 4);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 4);
    gtk_grid_set_row_homogeneous(GTK_GRID(grid), TRUE);
    gtk_grid_set_column_homogeneous(GTK_GRID(grid), TRUE);
    gtk_container_add(GTK_CONTAINER(window), grid);

    entry = gtk_entry_new();
    gtk_editable_set_editable(GTK_EDITABLE(entry), FALSE);
    gtk_entry_set_alignment(GTK_ENTRY(entry), 1.0);
    gtk_entry_set_text(GTK_ENTRY(entry), calc_display(&state));
    gtk_widget_set_can_focus(entry, FALSE);
    gtk_grid_attach(GTK_GRID(grid), entry, 0, 0, 4, 1);

    static const Btn btns[] = {
        {"C", 0, 1, 1}, {"⌫", 1, 1, 1}, {"%", 2, 1, 1}, {"/", 3, 1, 1},
        {"7", 0, 2, 1}, {"8", 1, 2, 1}, {"9", 2, 2, 1}, {"x", 3, 2, 1},
        {"4", 0, 3, 1}, {"5", 1, 3, 1}, {"6", 2, 3, 1}, {"-", 3, 3, 1},
        {"1", 0, 4, 1}, {"2", 1, 4, 1}, {"3", 2, 4, 1}, {"+", 3, 4, 1},
        {"±", 0, 5, 1}, {"0", 1, 5, 1}, {".", 2, 5, 1}, {"=", 3, 5, 1},
    };
    for (size_t i = 0; i < sizeof btns / sizeof btns[0]; i++) {
        GtkWidget *b = gtk_button_new_with_label(btns[i].label);
        gtk_widget_set_can_focus(b, FALSE);
        g_signal_connect(b, "clicked", G_CALLBACK(on_click), NULL);
        gtk_grid_attach(GTK_GRID(grid), b, btns[i].col, btns[i].row, btns[i].w, 1);
    }

    g_signal_connect(window, "key-press-event", G_CALLBACK(on_key), NULL);
    gtk_widget_show_all(window);
}

int main(int argc, char **argv) {
    GtkApplication *app = gtk_application_new("org.gtk.calculator", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
