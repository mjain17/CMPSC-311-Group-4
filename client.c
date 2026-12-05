#include <gtk/gtk.h>
#include <gio/gio.h>
#include <stdlib.h>
#include <string.h>

static void send_message_clicked(GtkButton *button, gpointer user_data)
{
    gpointer *widgets = user_data;

    const char *message = gtk_editable_get_text(GTK_EDITABLE(widgets[0]));

    GtkTextBuffer *chat_buffer = GTK_TEXT_BUFFER(widgets[1]);

    //saves username
    const char *username = g_object_get_data(G_OBJECT(button), "username");

    if (strlen(message) == 0)
        return;

    // Add message to chat history
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(chat_buffer, &end);

    char *line = g_strdup_printf("%s: %s\n", username, message);

    gtk_text_buffer_insert(chat_buffer, &end, line, -1);

    g_free(line);

    // Clear message input
    gtk_editable_set_text(GTK_EDITABLE(widgets[0]), "");
}

static void show_chat_window(GtkWidget *window, const char *username)
{
    // Create layout
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);

    gtk_widget_set_margin_top(box, 20);
    gtk_widget_set_margin_bottom(box, 20);
    gtk_widget_set_margin_start(box, 20);
    gtk_widget_set_margin_end(box, 20);

    // Create title
    GtkWidget *title = gtk_label_new("Chat Room");

    // Create connection status
    GtkWidget *status = gtk_label_new("Connected");

    // Create chat history
    GtkWidget *history = gtk_text_view_new();

    gtk_text_view_set_editable(GTK_TEXT_VIEW(history), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(history), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(history), GTK_WRAP_WORD_CHAR);

    GtkTextBuffer *chat_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(history));

    gtk_text_buffer_set_text(chat_buffer, "Welcome to the chat!\n", -1);

    // Create scrolling area
    GtkWidget *scroll = gtk_scrolled_window_new();

    gtk_widget_set_vexpand(scroll, TRUE);

    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), history);

    // Create message input
    GtkWidget *message_entry = gtk_entry_new();

    // Create send button
    GtkWidget *send_button = gtk_button_new_with_label("Send");

    // Store widgets for the callback
    gpointer *widgets = g_new(gpointer, 2);

    widgets[0] = message_entry;
    widgets[1] = chat_buffer;

    g_signal_connect(send_button, "clicked", G_CALLBACK(send_message_clicked), widgets);
    
    g_object_set_data_full(G_OBJECT(send_button), "widgets", widgets, g_free);
    //saves username
    g_object_set_data_full(G_OBJECT(send_button), "username", g_strdup(username), g_free);

    gtk_entry_set_placeholder_text(GTK_ENTRY(message_entry), "Type a message...");

    // Add widgets to layout
    gtk_box_append(GTK_BOX(box), title);
    gtk_box_append(GTK_BOX(box), status);
    gtk_box_append(GTK_BOX(box), scroll);
    gtk_box_append(GTK_BOX(box), message_entry);
    gtk_box_append(GTK_BOX(box), send_button);

    // Display chat window
    gtk_window_set_child(GTK_WINDOW(window), box);
}

static void connect_button_clicked(GtkButton *button, gpointer user_data)
{
    GtkWidget **entries = user_data;

    const char *username = gtk_editable_get_text(GTK_EDITABLE(entries[0]));

    const char *ip = gtk_editable_get_text(GTK_EDITABLE(entries[1]));

    const char *port = gtk_editable_get_text(GTK_EDITABLE(entries[2]));

    if (strlen(username) == 0 || strlen(ip) == 0 || strlen(port) == 0)
    {
        g_print("Please fill in all fields.\n");
        return;
    }

    GInetAddress *address = g_inet_address_new_from_string(ip);
    if (address == NULL) //checks if valid ip address
    {
        g_print("Invalid IP address.\n");
        return;
    }
    g_object_unref(address); //releases address

    char *end; //checks if valid number
    long port_number = strtol(port, &end, 10);

    if (*end != '\0' || port_number < 1 || port_number > 65535)
    {
        g_print("Invalid port.\n");
        return;
    }

    g_print("Username: %s\n", username);
    g_print("Server IP: %s\n", ip);
    g_print("Port: %s\n", port);
    
    //replaces login screen with chat screen
    GtkRoot *root = gtk_widget_get_root(GTK_WIDGET(button));
    GtkWidget *window = GTK_WIDGET(root);
    show_chat_window(window, username);

}

static void activate(GtkApplication *app, gpointer user_data)
{
    // Create window
    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Chat Application");
    gtk_window_set_default_size(GTK_WINDOW(window), 400, 350);

    // Create layout
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);

    gtk_widget_set_margin_top(box, 25);
    gtk_widget_set_margin_bottom(box, 25);
    gtk_widget_set_margin_start(box, 25);
    gtk_widget_set_margin_end(box, 25);

    // Create title
    GtkWidget *title = gtk_label_new("Welcome to Chat");

    // Create input fields
    GtkWidget *username = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(username), "Username");

    GtkWidget *server_ip = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(server_ip), "Server IP");

    GtkWidget *port = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(port), "Port");

    // Create connect button
    GtkWidget *connect_button = gtk_button_new_with_label("Connect");
    
    GtkWidget **entries = g_new(GtkWidget *, 3);
    entries[0] = username;
    entries[1] = server_ip;
    entries[2] = port;

    g_signal_connect(connect_button, "clicked", G_CALLBACK(connect_button_clicked), entries);

    // Add widgets to layout
    gtk_box_append(GTK_BOX(box), title);
    gtk_box_append(GTK_BOX(box), username);
    gtk_box_append(GTK_BOX(box), server_ip);
    gtk_box_append(GTK_BOX(box), port);
    gtk_box_append(GTK_BOX(box), connect_button);

    // Add layout to window
    gtk_window_set_child(GTK_WINDOW(window), box);

    // Display window
    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv)
{
    GtkApplication *app = gtk_application_new("com.chat.application", G_APPLICATION_DEFAULT_FLAGS);

    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);

    int status = g_application_run(G_APPLICATION(app), argc, argv);

    g_object_unref(app);

    return status;
}