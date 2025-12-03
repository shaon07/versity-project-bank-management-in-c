/* bank_gui.c
   GTK-based GUI Banking System
   Features:
   - Register
   - Login
   - Deposit
   - Withdraw (no overdraft)
   - Balance check
   - Generate statement
   - Update username
   - View user details
   - Data stored in JSON-like files: users.json, statements.json
*/

#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define USERS_FILE "users.json"
#define STATEMENTS_FILE "statements.json"
#define MAX_USERS 100
#define MAX_STATEMENTS 1000

/* User structure */
typedef struct
{
    int id;
    char username[50];
    char password[50];
    double balance;
} User;

/* Statement structure */
typedef struct
{
    int userId;
    char type[20];
    double amount;
    char date[20];
    char time[20];
} Statement;

/* Global data */
User users[MAX_USERS];
int userCount = 0;
Statement statements[MAX_STATEMENTS];
int statementCount = 0;
int loggedInUserIndex = -1;

/* GTK Widgets */
GtkWidget *main_window;
GtkWidget *main_stack;
GtkWidget *login_username_entry;
GtkWidget *login_password_entry;
GtkWidget *register_username_entry;
GtkWidget *register_password_entry;
GtkWidget *deposit_amount_entry;
GtkWidget *withdraw_amount_entry;
GtkWidget *update_username_entry;
GtkWidget *balance_label;
GtkWidget *user_info_label;
GtkWidget *statement_text_view;
GtkWidget *status_label;
GtkWidget *welcome_label;

/* Function prototypes */
void loadUsers();
void saveUsers();
void loadStatements();
void saveStatements();
void showMessage(GtkWidget *parent, const char *title, const char *message, GtkMessageType type);
void updateUI();
void switchToPage(const char *page_name);

/* --- Utility functions --- */
void getCurrentDate(char *dateBuf)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    sprintf(dateBuf, "%04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
}

void getCurrentTime(char *timeBuf)
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    int hour = tm.tm_hour;
    int minute = tm.tm_min;
    char suffix[3] = "AM";
    if (hour >= 12)
    {
        strcpy(suffix, "PM");
        if (hour > 12)
            hour -= 12;
    }
    else if (hour == 0)
    {
        hour = 12;
    }
    sprintf(timeBuf, "%02d:%02d %s", hour, minute, suffix);
}

/* --- File operations --- */
void loadUsers()
{
    FILE *f = fopen(USERS_FILE, "r");
    if (!f)
    {
        userCount = 0;
        return;
    }
    char line[256];
    if (!fgets(line, sizeof(line), f))
    {
        fclose(f);
        userCount = 0;
        return;
    }
    userCount = 0;
    while (fgets(line, sizeof(line), f) && userCount < MAX_USERS)
    {
        line[strcspn(line, "\n")] = 0;
        if (sscanf(line, " { \"id\": %d , \"username\": \"%[^\"]\" , \"password\": \"%[^\"]\" , \"balance\": %lf }",
                   &users[userCount].id,
                   users[userCount].username,
                   users[userCount].password,
                   &users[userCount].balance) == 4)
        {
            userCount++;
        }
    }
    fclose(f);
}

void saveUsers()
{
    FILE *f = fopen(USERS_FILE, "w");
    if (!f)
        return;
    fprintf(f, "[\n");
    for (int i = 0; i < userCount; ++i)
    {
        fprintf(f, " { \"id\": %d , \"username\": \"%s\" , \"password\": \"%s\" , \"balance\": %.2f }",
                users[i].id, users[i].username, users[i].password, users[i].balance);
        if (i < userCount - 1)
            fprintf(f, ",");
        fprintf(f, "\n");
    }
    fprintf(f, "]\n");
    fclose(f);
}

void loadStatements()
{
    FILE *f = fopen(STATEMENTS_FILE, "r");
    if (!f)
    {
        statementCount = 0;
        return;
    }
    char line[256];
    if (!fgets(line, sizeof(line), f))
    {
        fclose(f);
        statementCount = 0;
        return;
    }
    statementCount = 0;
    while (fgets(line, sizeof(line), f) && statementCount < MAX_STATEMENTS)
    {
        line[strcspn(line, "\n")] = 0;
        if (sscanf(line, " { \"userId\": %d , \"type\": \"%[^\"]\" , \"amount\": %lf , \"date\": \"%[^\"]\" , \"time\": \"%[^\"]\" }",
                   &statements[statementCount].userId,
                   statements[statementCount].type,
                   &statements[statementCount].amount,
                   statements[statementCount].date,
                   statements[statementCount].time) == 5)
        {
            statementCount++;
        }
    }
    fclose(f);
}

void saveStatements()
{
    FILE *f = fopen(STATEMENTS_FILE, "w");
    if (!f)
        return;
    fprintf(f, "[\n");
    for (int i = 0; i < statementCount; ++i)
    {
        fprintf(f, " { \"userId\": %d , \"type\": \"%s\" , \"amount\": %.2f , \"date\": \"%s\" , \"time\": \"%s\" }",
                statements[i].userId, statements[i].type, statements[i].amount,
                statements[i].date, statements[i].time);
        if (i < statementCount - 1)
            fprintf(f, ",");
        fprintf(f, "\n");
    }
    fprintf(f, "]\n");
    fclose(f);
}

void addStatement(int userId, const char *type, double amount)
{
    if (statementCount >= MAX_STATEMENTS)
        return;
    statements[statementCount].userId = userId;
    strncpy(statements[statementCount].type, type, sizeof(statements[statementCount].type) - 1);
    statements[statementCount].amount = amount;
    getCurrentDate(statements[statementCount].date);
    getCurrentTime(statements[statementCount].time);
    statementCount++;
    saveStatements();
}

/* --- Helper functions --- */
void showMessage(GtkWidget *parent, const char *title, const char *message, GtkMessageType type)
{
    GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(parent),
                                               GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                               type, GTK_BUTTONS_OK, "%s", message);
    gtk_window_set_title(GTK_WINDOW(dialog), title);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

void switchToPage(const char *page_name)
{
    gtk_stack_set_visible_child_name(GTK_STACK(main_stack), page_name);
}

void updateUI()
{
    if (loggedInUserIndex >= 0)
    {
        char welcome_text[100];
        sprintf(welcome_text, "Welcome, %s!", users[loggedInUserIndex].username);
        gtk_label_set_text(GTK_LABEL(welcome_label), welcome_text);

        char balance_text[50];
        sprintf(balance_text, "Balance: $%.2f", users[loggedInUserIndex].balance);
        gtk_label_set_text(GTK_LABEL(balance_label), balance_text);

        char user_info[200];
        sprintf(user_info, "User ID: %d\nUsername: %s\nBalance: $%.2f",
                users[loggedInUserIndex].id,
                users[loggedInUserIndex].username,
                users[loggedInUserIndex].balance);
        gtk_label_set_text(GTK_LABEL(user_info_label), user_info);
    }
}

/* --- Callback functions --- */
void on_login_clicked(GtkWidget *widget, gpointer data)
{
    const char *username = gtk_entry_get_text(GTK_ENTRY(login_username_entry));
    const char *password = gtk_entry_get_text(GTK_ENTRY(login_password_entry));

    for (int i = 0; i < userCount; ++i)
    {
        if (strcmp(users[i].username, username) == 0 &&
            strcmp(users[i].password, password) == 0)
        {
            loggedInUserIndex = i;
            gtk_entry_set_text(GTK_ENTRY(login_username_entry), "");
            gtk_entry_set_text(GTK_ENTRY(login_password_entry), "");
            updateUI();
            switchToPage("dashboard");
            return;
        }
    }
    showMessage(main_window, "Error", "Invalid username or password!", GTK_MESSAGE_ERROR);
}

void on_register_clicked(GtkWidget *widget, gpointer data)
{
    const char *username = gtk_entry_get_text(GTK_ENTRY(register_username_entry));
    const char *password = gtk_entry_get_text(GTK_ENTRY(register_password_entry));

    if (strlen(username) == 0 || strlen(password) == 0)
    {
        showMessage(main_window, "Error", "Please fill in all fields!", GTK_MESSAGE_ERROR);
        return;
    }

    if (userCount >= MAX_USERS)
    {
        showMessage(main_window, "Error", "Maximum users reached!", GTK_MESSAGE_ERROR);
        return;
    }

    for (int i = 0; i < userCount; ++i)
    {
        if (strcmp(users[i].username, username) == 0)
        {
            showMessage(main_window, "Error", "Username already taken!", GTK_MESSAGE_ERROR);
            return;
        }
    }

    User u;
    u.id = (userCount == 0) ? 1 : users[userCount - 1].id + 1;
    strncpy(u.username, username, sizeof(u.username) - 1);
    strncpy(u.password, password, sizeof(u.password) - 1);
    u.balance = 0.0;
    users[userCount++] = u;
    saveUsers();

    char msg[100];
    sprintf(msg, "Registration successful!\nYour User ID: %d", u.id);
    showMessage(main_window, "Success", msg, GTK_MESSAGE_INFO);

    gtk_entry_set_text(GTK_ENTRY(register_username_entry), "");
    gtk_entry_set_text(GTK_ENTRY(register_password_entry), "");
    switchToPage("login");
}

void on_deposit_clicked(GtkWidget *widget, gpointer data)
{
    const char *amount_str = gtk_entry_get_text(GTK_ENTRY(deposit_amount_entry));
    double amount = atof(amount_str);

    if (amount <= 0)
    {
        showMessage(main_window, "Error", "Please enter a valid amount!", GTK_MESSAGE_ERROR);
        return;
    }

    users[loggedInUserIndex].balance += amount;
    saveUsers();
    addStatement(users[loggedInUserIndex].id, "deposit", amount);

    char msg[100];
    sprintf(msg, "Deposited $%.2f successfully!\nNew Balance: $%.2f", amount, users[loggedInUserIndex].balance);
    showMessage(main_window, "Success", msg, GTK_MESSAGE_INFO);

    gtk_entry_set_text(GTK_ENTRY(deposit_amount_entry), "");
    updateUI();
}

void on_withdraw_clicked(GtkWidget *widget, gpointer data)
{
    const char *amount_str = gtk_entry_get_text(GTK_ENTRY(withdraw_amount_entry));
    double amount = atof(amount_str);

    if (amount <= 0)
    {
        showMessage(main_window, "Error", "Please enter a valid amount!", GTK_MESSAGE_ERROR);
        return;
    }

    if (users[loggedInUserIndex].balance < amount)
    {
        showMessage(main_window, "Error", "Insufficient balance!", GTK_MESSAGE_ERROR);
        return;
    }

    users[loggedInUserIndex].balance -= amount;
    saveUsers();
    addStatement(users[loggedInUserIndex].id, "withdraw", amount);

    char msg[100];
    sprintf(msg, "Withdrawn $%.2f successfully!\nNew Balance: $%.2f", amount, users[loggedInUserIndex].balance);
    showMessage(main_window, "Success", msg, GTK_MESSAGE_INFO);

    gtk_entry_set_text(GTK_ENTRY(withdraw_amount_entry), "");
    updateUI();
}

void on_view_statement_clicked(GtkWidget *widget, gpointer data)
{
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(statement_text_view));

    char statement_text[4096] = "";
    strcat(statement_text, "═══════════════════════════════════════════════════\n");
    strcat(statement_text, "  Type      │    Amount    │    Date    │   Time\n");
    strcat(statement_text, "═══════════════════════════════════════════════════\n");

    int found = 0;
    int uid = users[loggedInUserIndex].id;
    for (int i = 0; i < statementCount; ++i)
    {
        if (statements[i].userId == uid)
        {
            char line[200];
            sprintf(line, "  %-9s │  $%9.2f  │ %s │ %s\n",
                    statements[i].type,
                    statements[i].amount,
                    statements[i].date,
                    statements[i].time);
            strcat(statement_text, line);
            found = 1;
        }
    }

    if (!found)
    {
        strcat(statement_text, "         No transactions found\n");
    }
    strcat(statement_text, "═══════════════════════════════════════════════════\n");

    gtk_text_buffer_set_text(buffer, statement_text, -1);
    switchToPage("statement");
}

void on_update_username_clicked(GtkWidget *widget, gpointer data)
{
    const char *new_username = gtk_entry_get_text(GTK_ENTRY(update_username_entry));

    if (strlen(new_username) == 0)
    {
        showMessage(main_window, "Error", "Please enter a new username!", GTK_MESSAGE_ERROR);
        return;
    }

    if (strcmp(users[loggedInUserIndex].username, new_username) == 0)
    {
        showMessage(main_window, "Info", "This is already your current username.", GTK_MESSAGE_INFO);
        return;
    }

    for (int i = 0; i < userCount; ++i)
    {
        if (i != loggedInUserIndex && strcmp(users[i].username, new_username) == 0)
        {
            showMessage(main_window, "Error", "Username already taken!", GTK_MESSAGE_ERROR);
            return;
        }
    }

    char old_username[50];
    strcpy(old_username, users[loggedInUserIndex].username);
    strncpy(users[loggedInUserIndex].username, new_username, sizeof(users[loggedInUserIndex].username) - 1);
    saveUsers();

    char msg[150];
    sprintf(msg, "Username updated from '%s' to '%s'!", old_username, new_username);
    showMessage(main_window, "Success", msg, GTK_MESSAGE_INFO);

    gtk_entry_set_text(GTK_ENTRY(update_username_entry), "");
    updateUI();
}

void on_logout_clicked(GtkWidget *widget, gpointer data)
{
    loggedInUserIndex = -1;
    switchToPage("login");
}

void on_go_to_register(GtkWidget *widget, gpointer data)
{
    switchToPage("register");
}

void on_go_to_login(GtkWidget *widget, gpointer data)
{
    switchToPage("login");
}

void on_go_to_dashboard(GtkWidget *widget, gpointer data)
{
    switchToPage("dashboard");
}

void on_go_to_deposit(GtkWidget *widget, gpointer data)
{
    switchToPage("deposit");
}

void on_go_to_withdraw(GtkWidget *widget, gpointer data)
{
    switchToPage("withdraw");
}

void on_go_to_profile(GtkWidget *widget, gpointer data)
{
    updateUI();
    switchToPage("profile");
}

void on_go_to_update_username(GtkWidget *widget, gpointer data)
{
    switchToPage("update_username");
}

/* --- Apply CSS styling --- */
void apply_css()
{
    GtkCssProvider *provider = gtk_css_provider_new();
    const char *css =
        "window {"
        "    background-color: #1a1a2e;"
        "}"
        ".title-label {"
        "    font-size: 28px;"
        "    font-weight: bold;"
        "    color: #00d9ff;"
        "    margin: 20px;"
        "}"
        ".welcome-label {"
        "    font-size: 22px;"
        "    font-weight: bold;"
        "    color: #00ff88;"
        "    margin: 10px;"
        "}"
        ".balance-label {"
        "    font-size: 18px;"
        "    color: #ffcc00;"
        "    margin: 10px;"
        "}"
        ".info-label {"
        "    font-size: 14px;"
        "    color: #ffffff;"
        "    margin: 10px;"
        "}"
        "entry {"
        "    background-color: #16213e;"
        "    color: #ffffff;"
        "    border: 2px solid #0f3460;"
        "    border-radius: 8px;"
        "    padding: 10px;"
        "    font-size: 14px;"
        "    min-height: 20px;"
        "}"
        "entry:focus {"
        "    border-color: #00d9ff;"
        "}"
        ".primary-button {"
        "    background: linear-gradient(135deg, #00d9ff, #0077b6);"
        "    color: #ffffff;"
        "    font-weight: bold;"
        "    font-size: 14px;"
        "    border-radius: 8px;"
        "    padding: 12px 24px;"
        "    border: none;"
        "    min-height: 20px;"
        "}"
        ".primary-button:hover {"
        "    background: linear-gradient(135deg, #00b4d8, #0096c7);"
        "}"
        ".secondary-button {"
        "    background-color: #0f3460;"
        "    color: #00d9ff;"
        "    font-size: 14px;"
        "    border-radius: 8px;"
        "    padding: 10px 20px;"
        "    border: 2px solid #00d9ff;"
        "}"
        ".secondary-button:hover {"
        "    background-color: #16213e;"
        "}"
        ".danger-button {"
        "    background-color: #e63946;"
        "    color: #000000;"
        "    font-weight: bold;"
        "    font-size: 14px;"
        "    border-radius: 8px;"
        "    padding: 10px 20px;"
        "    border: none;"
        "}"
        ".danger-button:hover {"
        "    background-color: #d62839;"
        "    color: #000000;"
        "}"
        ".success-button {"
        "    background-color: #2a9d8f;"
        "    color: #ffffff;"
        "    font-weight: bold;"
        "    font-size: 14px;"
        "    border-radius: 8px;"
        "    padding: 12px 24px;"
        "    border: none;"
        "}"
        ".menu-button {"
        "    background-color: #16213e;"
        "    color: #000000;"
        "    font-size: 14px;"
        "    border-radius: 8px;"
        "    padding: 15px 30px;"
        "    border: 2px solid #0f3460;"
        "    min-width: 200px;"
        "}"
        ".menu-button:hover {"
        "    background-color: #0f3460;"
        "    border-color: #00d9ff;"
        "    color: #000000;"
        "}"
        "textview {"
        "    background-color: #16213e;"
        "    color: #00ff88;"
        "    font-family: monospace;"
        "    font-size: 12px;"
        "}"
        "textview text {"
        "    background-color: #16213e;"
        "    color: #00ff88;"
        "}";

    gtk_css_provider_load_from_data(provider, css, -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
                                              GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
}

/* --- Create pages --- */
GtkWidget *create_login_page()
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    GtkWidget *title = gtk_label_new("🏦 Banking System");
    gtk_style_context_add_class(gtk_widget_get_style_context(title), "title-label");

    GtkWidget *subtitle = gtk_label_new("Login to your account");
    gtk_style_context_add_class(gtk_widget_get_style_context(subtitle), "info-label");

    login_username_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(login_username_entry), "Username");
    gtk_widget_set_size_request(login_username_entry, 300, -1);

    login_password_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(login_password_entry), "Password");
    gtk_entry_set_visibility(GTK_ENTRY(login_password_entry), FALSE);
    gtk_widget_set_size_request(login_password_entry, 300, -1);

    GtkWidget *login_btn = gtk_button_new_with_label("Login");
    gtk_style_context_add_class(gtk_widget_get_style_context(login_btn), "primary-button");
    g_signal_connect(login_btn, "clicked", G_CALLBACK(on_login_clicked), NULL);

    GtkWidget *register_link = gtk_button_new_with_label("Don't have an account? Register");
    gtk_style_context_add_class(gtk_widget_get_style_context(register_link), "secondary-button");
    g_signal_connect(register_link, "clicked", G_CALLBACK(on_go_to_register), NULL);

    gtk_box_pack_start(GTK_BOX(box), title, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), subtitle, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(box), login_username_entry, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(box), login_password_entry, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(box), login_btn, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), register_link, FALSE, FALSE, 5);

    return box;
}

GtkWidget *create_register_page()
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    GtkWidget *title = gtk_label_new("📝 Register");
    gtk_style_context_add_class(gtk_widget_get_style_context(title), "title-label");

    GtkWidget *subtitle = gtk_label_new("Create a new account");
    gtk_style_context_add_class(gtk_widget_get_style_context(subtitle), "info-label");

    register_username_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(register_username_entry), "Choose Username");
    gtk_widget_set_size_request(register_username_entry, 300, -1);

    register_password_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(register_password_entry), "Choose Password");
    gtk_entry_set_visibility(GTK_ENTRY(register_password_entry), FALSE);
    gtk_widget_set_size_request(register_password_entry, 300, -1);

    GtkWidget *register_btn = gtk_button_new_with_label("Register");
    gtk_style_context_add_class(gtk_widget_get_style_context(register_btn), "success-button");
    g_signal_connect(register_btn, "clicked", G_CALLBACK(on_register_clicked), NULL);

    GtkWidget *back_btn = gtk_button_new_with_label("← Back to Login");
    gtk_style_context_add_class(gtk_widget_get_style_context(back_btn), "secondary-button");
    g_signal_connect(back_btn, "clicked", G_CALLBACK(on_go_to_login), NULL);

    gtk_box_pack_start(GTK_BOX(box), title, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), subtitle, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(box), register_username_entry, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(box), register_password_entry, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(box), register_btn, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), back_btn, FALSE, FALSE, 5);

    return box;
}

GtkWidget *create_dashboard_page()
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    welcome_label = gtk_label_new("Welcome!");
    gtk_style_context_add_class(gtk_widget_get_style_context(welcome_label), "welcome-label");

    balance_label = gtk_label_new("Balance: $0.00");
    gtk_style_context_add_class(gtk_widget_get_style_context(balance_label), "balance-label");

    GtkWidget *btn_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_halign(btn_box, GTK_ALIGN_CENTER);

    GtkWidget *deposit_btn = gtk_button_new_with_label("💰 Deposit");
    gtk_style_context_add_class(gtk_widget_get_style_context(deposit_btn), "menu-button");
    g_signal_connect(deposit_btn, "clicked", G_CALLBACK(on_go_to_deposit), NULL);

    GtkWidget *withdraw_btn = gtk_button_new_with_label("💸 Withdraw");
    gtk_style_context_add_class(gtk_widget_get_style_context(withdraw_btn), "menu-button");
    g_signal_connect(withdraw_btn, "clicked", G_CALLBACK(on_go_to_withdraw), NULL);

    GtkWidget *statement_btn = gtk_button_new_with_label("📊 View Statement");
    gtk_style_context_add_class(gtk_widget_get_style_context(statement_btn), "menu-button");
    g_signal_connect(statement_btn, "clicked", G_CALLBACK(on_view_statement_clicked), NULL);

    GtkWidget *profile_btn = gtk_button_new_with_label("👤 View Profile");
    gtk_style_context_add_class(gtk_widget_get_style_context(profile_btn), "menu-button");
    g_signal_connect(profile_btn, "clicked", G_CALLBACK(on_go_to_profile), NULL);

    GtkWidget *update_btn = gtk_button_new_with_label("✏️ Update Username");
    gtk_style_context_add_class(gtk_widget_get_style_context(update_btn), "menu-button");
    g_signal_connect(update_btn, "clicked", G_CALLBACK(on_go_to_update_username), NULL);

    GtkWidget *logout_btn = gtk_button_new_with_label("🚪 Logout");
    gtk_style_context_add_class(gtk_widget_get_style_context(logout_btn), "danger-button");
    g_signal_connect(logout_btn, "clicked", G_CALLBACK(on_logout_clicked), NULL);

    gtk_box_pack_start(GTK_BOX(btn_box), deposit_btn, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(btn_box), withdraw_btn, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(btn_box), statement_btn, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(btn_box), profile_btn, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(btn_box), update_btn, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(btn_box), logout_btn, FALSE, FALSE, 15);

    gtk_box_pack_start(GTK_BOX(box), welcome_label, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), balance_label, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), btn_box, FALSE, FALSE, 10);

    return box;
}

GtkWidget *create_deposit_page()
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    GtkWidget *title = gtk_label_new("💰 Deposit");
    gtk_style_context_add_class(gtk_widget_get_style_context(title), "title-label");

    deposit_amount_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(deposit_amount_entry), "Enter amount");
    gtk_widget_set_size_request(deposit_amount_entry, 300, -1);

    GtkWidget *deposit_btn = gtk_button_new_with_label("Deposit");
    gtk_style_context_add_class(gtk_widget_get_style_context(deposit_btn), "success-button");
    g_signal_connect(deposit_btn, "clicked", G_CALLBACK(on_deposit_clicked), NULL);

    GtkWidget *back_btn = gtk_button_new_with_label("← Back to Dashboard");
    gtk_style_context_add_class(gtk_widget_get_style_context(back_btn), "secondary-button");
    g_signal_connect(back_btn, "clicked", G_CALLBACK(on_go_to_dashboard), NULL);

    gtk_box_pack_start(GTK_BOX(box), title, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), deposit_amount_entry, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), deposit_btn, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), back_btn, FALSE, FALSE, 10);

    return box;
}

GtkWidget *create_withdraw_page()
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    GtkWidget *title = gtk_label_new("💸 Withdraw");
    gtk_style_context_add_class(gtk_widget_get_style_context(title), "title-label");

    withdraw_amount_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(withdraw_amount_entry), "Enter amount");
    gtk_widget_set_size_request(withdraw_amount_entry, 300, -1);

    GtkWidget *withdraw_btn = gtk_button_new_with_label("Withdraw");
    gtk_style_context_add_class(gtk_widget_get_style_context(withdraw_btn), "primary-button");
    g_signal_connect(withdraw_btn, "clicked", G_CALLBACK(on_withdraw_clicked), NULL);

    GtkWidget *back_btn = gtk_button_new_with_label("← Back to Dashboard");
    gtk_style_context_add_class(gtk_widget_get_style_context(back_btn), "secondary-button");
    g_signal_connect(back_btn, "clicked", G_CALLBACK(on_go_to_dashboard), NULL);

    gtk_box_pack_start(GTK_BOX(box), title, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), withdraw_amount_entry, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), withdraw_btn, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), back_btn, FALSE, FALSE, 10);

    return box;
}

GtkWidget *create_statement_page()
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    GtkWidget *title = gtk_label_new("📊 Transaction Statement");
    gtk_style_context_add_class(gtk_widget_get_style_context(title), "title-label");

    GtkWidget *scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_size_request(scrolled, 500, 300);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);

    statement_text_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(statement_text_view), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(statement_text_view), FALSE);
    gtk_container_add(GTK_CONTAINER(scrolled), statement_text_view);

    GtkWidget *back_btn = gtk_button_new_with_label("← Back to Dashboard");
    gtk_style_context_add_class(gtk_widget_get_style_context(back_btn), "secondary-button");
    g_signal_connect(back_btn, "clicked", G_CALLBACK(on_go_to_dashboard), NULL);

    gtk_box_pack_start(GTK_BOX(box), title, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), scrolled, TRUE, TRUE, 10);
    gtk_box_pack_start(GTK_BOX(box), back_btn, FALSE, FALSE, 10);

    return box;
}

GtkWidget *create_profile_page()
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    GtkWidget *title = gtk_label_new("👤 User Profile");
    gtk_style_context_add_class(gtk_widget_get_style_context(title), "title-label");

    user_info_label = gtk_label_new("Loading...");
    gtk_style_context_add_class(gtk_widget_get_style_context(user_info_label), "info-label");
    gtk_label_set_justify(GTK_LABEL(user_info_label), GTK_JUSTIFY_CENTER);

    GtkWidget *back_btn = gtk_button_new_with_label("← Back to Dashboard");
    gtk_style_context_add_class(gtk_widget_get_style_context(back_btn), "secondary-button");
    g_signal_connect(back_btn, "clicked", G_CALLBACK(on_go_to_dashboard), NULL);

    gtk_box_pack_start(GTK_BOX(box), title, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), user_info_label, FALSE, FALSE, 20);
    gtk_box_pack_start(GTK_BOX(box), back_btn, FALSE, FALSE, 10);

    return box;
}

GtkWidget *create_update_username_page()
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    GtkWidget *title = gtk_label_new("✏️ Update Username");
    gtk_style_context_add_class(gtk_widget_get_style_context(title), "title-label");

    update_username_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(update_username_entry), "Enter new username");
    gtk_widget_set_size_request(update_username_entry, 300, -1);

    GtkWidget *update_btn = gtk_button_new_with_label("Update");
    gtk_style_context_add_class(gtk_widget_get_style_context(update_btn), "primary-button");
    g_signal_connect(update_btn, "clicked", G_CALLBACK(on_update_username_clicked), NULL);

    GtkWidget *back_btn = gtk_button_new_with_label("← Back to Dashboard");
    gtk_style_context_add_class(gtk_widget_get_style_context(back_btn), "secondary-button");
    g_signal_connect(back_btn, "clicked", G_CALLBACK(on_go_to_dashboard), NULL);

    gtk_box_pack_start(GTK_BOX(box), title, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), update_username_entry, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), update_btn, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), back_btn, FALSE, FALSE, 10);

    return box;
}

/* --- Main --- */
int main(int argc, char *argv[])
{
    gtk_init(&argc, &argv);

    /* Load data */
    loadUsers();
    loadStatements();

    /* Apply CSS */
    apply_css();

    /* Create main window */
    main_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(main_window), "Banking System");
    gtk_window_set_default_size(GTK_WINDOW(main_window), 600, 500);
    gtk_window_set_position(GTK_WINDOW(main_window), GTK_WIN_POS_CENTER);
    g_signal_connect(main_window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    /* Create stack for pages */
    main_stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(main_stack), GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
    gtk_stack_set_transition_duration(GTK_STACK(main_stack), 300);

    /* Add pages */
    gtk_stack_add_named(GTK_STACK(main_stack), create_login_page(), "login");
    gtk_stack_add_named(GTK_STACK(main_stack), create_register_page(), "register");
    gtk_stack_add_named(GTK_STACK(main_stack), create_dashboard_page(), "dashboard");
    gtk_stack_add_named(GTK_STACK(main_stack), create_deposit_page(), "deposit");
    gtk_stack_add_named(GTK_STACK(main_stack), create_withdraw_page(), "withdraw");
    gtk_stack_add_named(GTK_STACK(main_stack), create_statement_page(), "statement");
    gtk_stack_add_named(GTK_STACK(main_stack), create_profile_page(), "profile");
    gtk_stack_add_named(GTK_STACK(main_stack), create_update_username_page(), "update_username");

    gtk_container_add(GTK_CONTAINER(main_window), main_stack);

    /* Show all widgets */
    gtk_widget_show_all(main_window);

    /* Start main loop */
    gtk_main();

    return 0;
}
