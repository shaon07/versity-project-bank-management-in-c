/* bank.c
   Simple console-based Banking System (beginner friendly)
   Features:
   - Register
   - Login
   - Deposit
   - Withdraw (no overdraft)
   - Balance check
   - Generate statement (table format)
   - Data stored in JSON-like files: users.json, statements.json
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define USERS_FILE "users.json"
#define STATEMENTS_FILE "statements.json"
#define MAX_USERS 100
#define MAX_STATEMENTS 1000

#define ANSI_RED "\033[31m"
#define ANSI_GREEN "\033[32m"
#define ANSI_YELLOW "\033[33m"
#define ANSI_BLUE "\033[34m"
#define ANSI_MAGENTA "\033[35m"
#define ANSI_CYAN "\033[36m"
#define ANSI_RESET "\033[0m"
#define ANSI_BOLD "\033[1m"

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
    char type[20]; /* "deposit" / "withdraw" */
    double amount;
    char date[20]; /* YYYY-MM-DD */
    char time[20]; /* HH:MM AM/PM */
} Statement;

/* In-memory storage */
User users[MAX_USERS];
int userCount = 0;
Statement statements[MAX_STATEMENTS];
int statementCount = 0;

/* Logged in user index (or -1 if none) */
int loggedInUserIndex = -1;

/* --- Utility: get current date and time strings --- */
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

/* --- File load/save functions --- */
/* Load users from USERS_FILE (simple JSON-like) */
void loadUsers()
{
    FILE *f = fopen(USERS_FILE, "r");
    if (!f)
    {
        userCount = 0;
        return;
    }
    char line[256];
    // Skip opening [
    if (!fgets(line, sizeof(line), f))
    {
        fclose(f);
        userCount = 0;
        return;
    }
    userCount = 0;
    while (fgets(line, sizeof(line), f) && userCount < MAX_USERS)
    {
        // Trim trailing newline if present
        line[strcspn(line, "\n")] = 0;
        // Flexible parsing with spaces after ':' and leading whitespace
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

/* Save users to USERS_FILE */
void saveUsers()
{
    FILE *f = fopen(USERS_FILE, "w");
    if (!f)
    {
        printf(ANSI_RED "Error: could not save users to file.\n" ANSI_RESET);
        return;
    }
    fprintf(f, "[\n");
    for (int i = 0; i < userCount; ++i)
    {
        fprintf(f, " { \"id\": %d , \"username\": \"%s\" , \"password\": \"%s\" , \"balance\": %.2f }",
                users[i].id,
                users[i].username,
                users[i].password,
                users[i].balance);
        if (i < userCount - 1)
            fprintf(f, ",");
        fprintf(f, "\n");
    }
    fprintf(f, "]\n");
    fclose(f);
}

/* Load statements from STATEMENTS_FILE */
void loadStatements()
{
    FILE *f = fopen(STATEMENTS_FILE, "r");
    if (!f)
    {
        statementCount = 0;
        return;
    }
    char line[256];
    // Skip opening [
    if (!fgets(line, sizeof(line), f))
    {
        fclose(f);
        statementCount = 0;
        return;
    }
    statementCount = 0;
    while (fgets(line, sizeof(line), f) && statementCount < MAX_STATEMENTS)
    {
        // Trim trailing newline if present
        line[strcspn(line, "\n")] = 0;
        // Flexible parsing with spaces after ':' and leading whitespace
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

/* Save statements to STATEMENTS_FILE */
void saveStatements()
{
    FILE *f = fopen(STATEMENTS_FILE, "w");
    if (!f)
    {
        printf(ANSI_RED "Error: could not save statements to file.\n" ANSI_RESET);
        return;
    }
    fprintf(f, "[\n");
    for (int i = 0; i < statementCount; ++i)
    {
        fprintf(f, " { \"userId\": %d , \"type\": \"%s\" , \"amount\": %.2f , \"date\": \"%s\" , \"time\": \"%s\" }",
                statements[i].userId,
                statements[i].type,
                statements[i].amount,
                statements[i].date,
                statements[i].time);
        if (i < statementCount - 1)
            fprintf(f, ",");
        fprintf(f, "\n");
    }
    fprintf(f, "]\n");
    fclose(f);
}

/* --- Statement helper --- */
void addStatement(int userId, const char *type, double amount)
{
    if (statementCount >= MAX_STATEMENTS)
    {
        printf(ANSI_RED "Statement storage full, cannot add more transactions.\n" ANSI_RESET);
        return;
    }
    statements[statementCount].userId = userId;
    strncpy(statements[statementCount].type, type, sizeof(statements[statementCount].type) - 1);
    statements[statementCount].amount = amount;
    getCurrentDate(statements[statementCount].date);
    getCurrentTime(statements[statementCount].time);
    statementCount++;
    saveStatements();
}

/* --- Application features --- */
/* Register new user */
void registerUser()
{
    if (userCount >= MAX_USERS)
    {
        printf(ANSI_RED "Max users reached.\n" ANSI_RESET);
        return;
    }
    char username[50], password[50];
    printf(ANSI_GREEN "Choose a username: " ANSI_RESET);
    scanf("%s", username);
    while (getchar() != '\n')
        ;
    /* Check if username exists */
    for (int i = 0; i < userCount; ++i)
    {
        if (strcmp(users[i].username, username) == 0)
        {
            printf(ANSI_RED "Username already taken. Try another.\n" ANSI_RESET);
            return;
        }
    }
    printf(ANSI_GREEN "Choose a password: " ANSI_RESET);
    scanf("%s", password);
    while (getchar() != '\n')
        ;
    User u;
    u.id = (userCount == 0) ? 1 : users[userCount - 1].id + 1;
    strncpy(u.username, username, sizeof(u.username) - 1);
    strncpy(u.password, password, sizeof(u.password) - 1);
    u.balance = 0.0;
    users[userCount++] = u;
    saveUsers();
    printf(ANSI_GREEN "Registration successful! Your user ID: %d\n" ANSI_RESET, u.id);
}

/* Login */
int login()
{
    char username[50], password[50];
    printf(ANSI_GREEN "Username: " ANSI_RESET);
    scanf("%s", username);
    while (getchar() != '\n')
        ;
    printf(ANSI_GREEN "Password: " ANSI_RESET);
    scanf("%s", password);
    while (getchar() != '\n')
        ;
    for (int i = 0; i < userCount; ++i)
    {
        if (strcmp(users[i].username, username) == 0 &&
            strcmp(users[i].password, password) == 0)
        {
            loggedInUserIndex = i;
            printf(ANSI_GREEN "Login successful. Welcome, %s!\n" ANSI_RESET, users[i].username);
            return 1;
        }
    }
    printf(ANSI_RED "Login failed. Check username/password.\n" ANSI_RESET);
    return 0;
}

/* Deposit */
void deposit()
{
    if (loggedInUserIndex < 0)
        return;
    double amount;
    printf(ANSI_GREEN "Enter deposit amount: " ANSI_RESET);
    if (scanf("%lf", &amount) != 1 || amount <= 0)
    {
        while (getchar() != '\n')
            ;
        printf(ANSI_RED "Invalid amount.\n" ANSI_RESET);
        return;
    }
    while (getchar() != '\n')
        ;
    users[loggedInUserIndex].balance += amount;
    saveUsers();
    addStatement(users[loggedInUserIndex].id, "deposit", amount);
    printf(ANSI_GREEN "Deposited %.2f successfully. New balance: %.2f\n" ANSI_RESET,
           amount, users[loggedInUserIndex].balance);
}

/* Withdraw */
void withdraw()
{
    if (loggedInUserIndex < 0)
        return;
    double amount;
    printf(ANSI_GREEN "Enter withdraw amount: " ANSI_RESET);
    if (scanf("%lf", &amount) != 1 || amount <= 0)
    {
        while (getchar() != '\n')
            ;
        printf(ANSI_RED "Invalid amount.\n" ANSI_RESET);
        return;
    }
    while (getchar() != '\n')
        ;
    if (users[loggedInUserIndex].balance < amount)
    {
        printf(ANSI_RED "Insufficient balance. Withdrawal blocked.\n" ANSI_RESET);
        return;
    }
    users[loggedInUserIndex].balance -= amount;
    saveUsers();
    addStatement(users[loggedInUserIndex].id, "withdraw", amount);
    printf(ANSI_GREEN "Withdrawn %.2f successfully. New balance: %.2f\n" ANSI_RESET,
           amount, users[loggedInUserIndex].balance);
}

/* Balance check */
void checkBalance()
{
    if (loggedInUserIndex < 0)
        return;
    printf(ANSI_GREEN "Current balance: $%.2f\n" ANSI_RESET, users[loggedInUserIndex].balance);
}

/* Generate statement in table format */
void generateStatement()
{
    if (loggedInUserIndex < 0)
        return;
    int uid = users[loggedInUserIndex].id;
    printf(ANSI_CYAN "\nTransaction Statement for %s\n" ANSI_RESET, users[loggedInUserIndex].username);
    printf(ANSI_YELLOW "----------------------------------------------\n" ANSI_RESET);
    printf(ANSI_YELLOW "| %-8s | %-10s | %-10s | %-8s |\n" ANSI_RESET, "Type", "Amount", "Date", "Time");
    printf(ANSI_YELLOW "----------------------------------------------\n" ANSI_RESET);
    int found = 0;
    for (int i = 0; i < statementCount; ++i)
    {
        if (statements[i].userId == uid)
        {
            printf(ANSI_CYAN "| %-8s | $%9.2f | %-10s | %-8s |\n" ANSI_RESET,
                   statements[i].type,
                   statements[i].amount,
                   statements[i].date,
                   statements[i].time);
            found = 1;
        }
    }
    if (!found)
    {
        printf(ANSI_YELLOW "| %-36s |\n" ANSI_RESET, " No transactions found ");
    }
    printf(ANSI_YELLOW "----------------------------------------------\n" ANSI_RESET);
}

/* Update username */
void updateUsername()
{
    if (loggedInUserIndex < 0)
        return;
    char newUsername[50];
    printf(ANSI_GREEN "Enter new username: " ANSI_RESET);
    scanf("%s", newUsername);
    while (getchar() != '\n')
        ;
    /* Check if new username already exists */
    for (int i = 0; i < userCount; ++i)
    {
        if (i != loggedInUserIndex && strcmp(users[i].username, newUsername) == 0)
        {
            printf(ANSI_RED "Username already taken. Try another.\n" ANSI_RESET);
            return;
        }
    }
    /* Check if new username is the same as current */
    if (strcmp(users[loggedInUserIndex].username, newUsername) == 0)
    {
        printf(ANSI_YELLOW "This is already your current username.\n" ANSI_RESET);
        return;
    }
    char oldUsername[50];
    strncpy(oldUsername, users[loggedInUserIndex].username, sizeof(oldUsername) - 1);
    strncpy(users[loggedInUserIndex].username, newUsername, sizeof(users[loggedInUserIndex].username) - 1);
    saveUsers();
    printf(ANSI_GREEN "Username updated successfully from '%s' to '%s'!\n" ANSI_RESET, oldUsername, newUsername);
}

/* Show current user details */
void showUserDetails()
{
    if (loggedInUserIndex < 0)
        return;
    User *user = &users[loggedInUserIndex];
    printf(ANSI_CYAN "\n");
    printf(ANSI_BOLD ANSI_CYAN "╔════════════════════════════════════════╗\n" ANSI_RESET);
    printf(ANSI_BOLD ANSI_CYAN "║" ANSI_RESET ANSI_BOLD ANSI_YELLOW "     USER PROFILE DETAILS" ANSI_BOLD ANSI_CYAN "          ║\n" ANSI_RESET);
    printf(ANSI_BOLD ANSI_CYAN "╠═════════════════════════════════════════╣\n" ANSI_RESET);
    printf(ANSI_BOLD ANSI_CYAN "║" ANSI_RESET " User ID        :   " ANSI_BOLD ANSI_GREEN "%d" ANSI_BOLD ANSI_CYAN "%*s║\n" ANSI_RESET, user->id, 20, "");
    printf(ANSI_BOLD ANSI_CYAN "║" ANSI_RESET " Username       :    " ANSI_BOLD ANSI_GREEN "%s" ANSI_BOLD ANSI_CYAN "%*s║\n" ANSI_RESET, user->username, (int)(20 - strlen(user->username)), "");
    printf(ANSI_BOLD ANSI_CYAN "║" ANSI_RESET " Account Balance:" ANSI_BOLD ANSI_GREEN "$%.2f" ANSI_BOLD ANSI_CYAN "%*s║\n" ANSI_RESET, user->balance, 15, "");
    printf(ANSI_BOLD ANSI_CYAN "╚═════════════════════════════════════════╝\n" ANSI_RESET);
    printf(ANSI_CYAN "\n" ANSI_RESET);
}

/* --- UI Functions --- */
void print_banner()
{
    printf(ANSI_BOLD ANSI_MAGENTA "╔══════════════════════════════════════════════════════╗\n" ANSI_RESET);
    printf(ANSI_BOLD ANSI_MAGENTA "║" ANSI_RESET ANSI_BOLD ANSI_CYAN "          Welcome to Vite-Style Banking System!        " ANSI_BOLD ANSI_MAGENTA "║\n" ANSI_RESET);
    printf(ANSI_BOLD ANSI_MAGENTA "╚══════════════════════════════════════════════════════╝\n" ANSI_RESET);
    printf("\n");
}

void print_menu(int logged_in)
{
    if (logged_in)
    {
        printf(ANSI_GREEN "Logged in as: %s\n" ANSI_RESET, users[loggedInUserIndex].username);
        printf(ANSI_YELLOW "═══════════════════════════════════════════════════════════\n" ANSI_RESET);
        printf(ANSI_BOLD ANSI_BLUE "3. " ANSI_RESET "💰 Deposit\n");
        printf(ANSI_BOLD ANSI_BLUE "4. " ANSI_RESET "💸 Withdraw\n");
        printf(ANSI_BOLD ANSI_BLUE "5. " ANSI_RESET "💳 Check Balance\n");
        printf(ANSI_BOLD ANSI_BLUE "6. " ANSI_RESET "📊 Generate Statement\n");
        printf(ANSI_BOLD ANSI_BLUE "9. " ANSI_RESET "✏️ Update Username\n");
        printf(ANSI_BOLD ANSI_BLUE "10. " ANSI_RESET "👁️ View User Details\n");
        printf(ANSI_BOLD ANSI_BLUE "7. " ANSI_RESET "🚪 Logout\n");
        printf(ANSI_BOLD ANSI_RED "8. " ANSI_RESET "❌ Exit\n");
        printf(ANSI_YELLOW "═══════════════════════════════════════════════════════════\n" ANSI_RESET);
    }
    else
    {
        printf(ANSI_YELLOW "═══════════════════════════════════════════════════════════\n" ANSI_RESET);
        printf(ANSI_BOLD ANSI_BLUE "1. " ANSI_RESET "👤 Register\n");
        printf(ANSI_BOLD ANSI_BLUE "2. " ANSI_RESET "🔐 Login\n");
        printf(ANSI_BOLD ANSI_RED "8. " ANSI_RESET "❌ Exit\n");
        printf(ANSI_YELLOW "═══════════════════════════════════════════════════════════\n" ANSI_RESET);
    }
}

/* --- Main flow --- */
int main()
{
    /* load data */
    loadUsers();
    loadStatements();
    print_banner();

    int choice;
    int running = 1;
    while (running)
    {
        print_menu(loggedInUserIndex >= 0);
        printf(ANSI_CYAN "Enter your choice: " ANSI_RESET);
        if (scanf("%d", &choice) != 1)
        {
            while (getchar() != '\n')
                ; /* flush */
            printf(ANSI_RED "Invalid input! Please enter a number.\n" ANSI_RESET);
            continue;
        }
        while (getchar() != '\n')
            ; /* clear buffer */

        int logged_in = (loggedInUserIndex >= 0);
        if (logged_in)
        {
            switch (choice)
            {
            case 3:
                deposit();
                break;
            case 4:
                withdraw();
                break;
            case 5:
                checkBalance();
                break;
            case 6:
                generateStatement();
                break;
            case 9:
                updateUsername();
                break;
            case 10:
                showUserDetails();
                break;
            case 7:
                loggedInUserIndex = -1;
                printf(ANSI_GREEN "Logged out successfully!\n" ANSI_RESET);
                break;

            case 8:
                running = 0;
                break;
            default:
                printf(ANSI_RED "Invalid choice.\n" ANSI_RESET);
                break;
            }
        }
        else
        {
            switch (choice)
            {
            case 1:
                registerUser();
                break;
            case 2:
                if (login())
                {
                    // Note: login() already sets loggedInUserIndex and prints success
                }
                break;
            case 8:
                running = 0;
                break;
            default:
                printf(ANSI_RED "Invalid choice.\n" ANSI_RESET);
                break;
            }
        }
        if (running)
        {
            printf("\n");
        }
    }
    saveUsers();
    saveStatements();
    printf(ANSI_GREEN "Thank you for using the banking system! Goodbye!\n" ANSI_RESET);
    return 0;
}