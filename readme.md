# Banking System in C — Full Student‑Friendly Documentation

> **Goal:** Explain the entire `bank.c` program in plain language so any fresher can understand what each line does, why it exists, and how the whole app works—from building to running, data storage, and design choices. Includes FAQs, troubleshooting, and optional improvements (like safer JSON parsing with a library).

---

## 1) What this program is

A beginner‑friendly, console‑based **Banking System** written in C. It lets you:

- **Register** a new user
- **Login** with username & password
- **Deposit** money
- **Withdraw** money (no overdraft allowed)
- **Check balance**
- **Generate a statement** (table printed on the console)
- Store data in two JSON-like files: `users.json` and `statements.json`

You run it in a terminal (Command Prompt/PowerShell on Windows, or any shell on Linux/macOS).

---

## 2) Files and data

- **Source Code**: `bank.c`
- **Data Files** (created/updated by the program):

  - `users.json` — list of users with `id`, `username`, `password`, `balance`
  - `statements.json` — list of transactions with `userId`, `type`, `amount`, `date`, `time`

**Important:** The program writes/reads simple JSON‑like lines. It does **not** use a full JSON parser; it uses `sscanf` patterns, so the text format must match the expected shape (shown below).

**Example `users.json`:**

```json
[
  { "id": 1, "username": "shaon", "password": "1234", "balance": 63997.0 },
  { "id": 2, "username": "bob", "password": "1234", "balance": 0.0 },
  { "id": 3, "username": "emon", "password": "1234", "balance": 46000.0 }
]
```

**Example `statements.json`:**

```json
[
  {
    "userId": 1,
    "type": "deposit",
    "amount": 6000.0,
    "date": "2025-10-19",
    "time": "08:53 PM"
  },
  {
    "userId": 1,
    "type": "withdraw",
    "amount": 2000.0,
    "date": "2025-10-19",
    "time": "08:53 PM"
  },
  {
    "userId": 1,
    "type": "withdraw",
    "amount": 3.0,
    "date": "2025-10-19",
    "time": "09:03 PM"
  },
  {
    "userId": 1,
    "type": "deposit",
    "amount": 60000.0,
    "date": "2025-10-19",
    "time": "09:16 PM"
  },
  {
    "userId": 3,
    "type": "deposit",
    "amount": 50000.0,
    "date": "2025-10-20",
    "time": "10:53 PM"
  },
  {
    "userId": 3,
    "type": "withdraw",
    "amount": 4000.0,
    "date": "2025-10-20",
    "time": "10:53 PM"
  }
]
```

---

## 3) How to build and run

### Build (Linux/macOS)

```bash
gcc bank.c -o bank
```

Run:

```bash
./bank
```

### Build (Windows, using MinGW)

```bash
gcc bank.c -o bank.exe
```

Run:

```bash
bank.exe
```

> If you don’t have GCC, install it (e.g., Xcode Command Line Tools on macOS, build‑essential on Ubuntu, or MinGW on Windows).

---

## 4) Line‑by‑line walkthrough with explanations

> The comments below mirror your code’s structure. Read alongside `bank.c`.

### 4.1 Includes & Macros

```c
#include <stdio.h>   // printf, scanf, FILE, fopen, fclose, etc.
#include <stdlib.h>  // general utilities (not heavily used here)
#include <string.h>  // strcmp, strncpy, strcspn, strcpy
#include <time.h>    // time, localtime for date/time strings
```

These headers give access to input/output, strings, and time functions.

```c
#define USERS_FILE "users.json"
#define STATEMENTS_FILE "statements.json"
#define MAX_USERS 100
#define MAX_STATEMENTS 1000
```

These define constants for filenames and **maximum** numbers of users/statements held in memory.

```c
#define ANSI_RED     "\033[31m"
#define ANSI_GREEN   "\033[32m"
#define ANSI_YELLOW  "\033[33m"
#define ANSI_BLUE    "\033[34m"
#define ANSI_MAGENTA "\033[35m"
#define ANSI_CYAN    "\033[36m"
#define ANSI_RESET   "\033[0m"
#define ANSI_BOLD    "\033[1m"
```

These are **ANSI color codes** for nicer terminal output. They work on most Unix terminals. On Windows CMD, they may require enabling ANSI support (PowerShell usually fine).

### 4.2 Data Models (Structs)

```c
typedef struct {
    int id;
    char username[50];
    char password[50];
    double balance;
} User;
```

A **User** has an integer `id`, a `username`, a `password`, and a `balance` (double number).

```c
typedef struct {
    int userId;
    char type[20];   // "deposit" or "withdraw"
    double amount;
    char date[20];   // YYYY-MM-DD
    char time[20];   // HH:MM AM/PM
} Statement;
```

A **Statement** stores one transaction: which user (`userId`), the transaction `type`, the `amount`, and when it happened (`date` + `time` strings).

### 4.3 Global In‑Memory Storage

```c
User users[MAX_USERS];
int userCount = 0;
Statement statements[MAX_STATEMENTS];
int statementCount = 0;
int loggedInUserIndex = -1; // -1 means 'no one is logged in'
```

We keep users and statements in arrays while the program runs. We also track how many elements are used, and who is currently logged in.

### 4.4 Date/Time Helpers

```c
void getCurrentDate(char *dateBuf) {
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    sprintf(dateBuf, "%04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
}
```

- `time(NULL)` gets current time.
- `localtime` converts to local components (year, month, day, etc.).
- `sprintf` writes a formatted date like `2025-11-08` into `dateBuf`.

```c
void getCurrentTime(char *timeBuf) {
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    int hour = tm.tm_hour; // 0..23
    int minute = tm.tm_min;
    char suffix[3] = "AM";
    if (hour >= 12) { strcpy(suffix, "PM"); if (hour > 12) hour -= 12; }
    else if (hour == 0) { hour = 12; }
    sprintf(timeBuf, "%02d:%02d %s", hour, minute, suffix);
}
```

Converts 24‑hour time into 12‑hour format with AM/PM and writes like `07:35 PM`.

### 4.5 Loading & Saving Users

```c
void loadUsers() {
    FILE *f = fopen(USERS_FILE, "r");
    if (!f) { userCount = 0; return; }
```

Open the users file for reading. If it doesn’t exist, assume zero users.

```c
    char line[256];
    if (!fgets(line, sizeof(line), f)) { fclose(f); userCount = 0; return; }
```

Read the first line (expected `[`), and if missing, stop.

```c
    userCount = 0;
    while (fgets(line, sizeof(line), f) && userCount < MAX_USERS) {
        line[strcspn(line, "\n")] = 0; // remove newline
        if (sscanf(
            line,
            " { \"id\": %d , \"username\": \"%[^\"]\" , \"password\": \"%[^\"]\" , \"balance\": %lf }",
            &users[userCount].id,
            users[userCount].username,
            users[userCount].password,
            &users[userCount].balance
        ) == 4) {
            userCount++;
        }
    }
    fclose(f);
}
```

- Loop over each subsequent line, try to parse using `sscanf` with a strict pattern.
- If a line matches the expected shape, fill a `User` and increment `userCount`.
- Close the file.

```c
void saveUsers() {
    FILE *f = fopen(USERS_FILE, "w");
    if (!f) { printf("Error...\n"); return; }
    fprintf(f, "[\n");
    for (int i = 0; i < userCount; ++i) {
        fprintf(f,
            " { \"id\": %d , \"username\": \"%s\" , \"password\": \"%s\" , \"balance\": %.2f }",
            users[i].id, users[i].username, users[i].password, users[i].balance);
        if (i < userCount - 1) fprintf(f, ",");
        fprintf(f, "\n");
    }
    fprintf(f, "]\n");
    fclose(f);
}
```

Write the in‑memory array back to the file in the same simple JSON‑like format.

### 4.6 Loading & Saving Statements

These functions mirror the user load/save but with different fields.

```c
void loadStatements() { /* open file, read '[', then parse each line into Statement */ }
void saveStatements() { /* write '[', then each Statement line, then ']' */ }
```

The parsing format expects the exact form (spaces and commas roughly as shown). If the file differs, parsing may skip lines.

### 4.7 Adding a Statement

```c
void addStatement(int userId, const char *type, double amount) {
    if (statementCount >= MAX_STATEMENTS) { printf("Statement storage full...\n"); return; }
    statements[statementCount].userId = userId;
    strncpy(statements[statementCount].type, type, sizeof(statements[statementCount].type) - 1);
    statements[statementCount].amount = amount;
    getCurrentDate(statements[statementCount].date);
    getCurrentTime(statements[statementCount].time);
    statementCount++;
    saveStatements();
}
```

Create a new `Statement` in memory with current date/time, then **immediately** write the whole list back to file by calling `saveStatements()`.

> **Note:** `strncpy` doesn’t automatically add a `\0` if the source string is equal to or longer than the destination. In practice here, `type` is small ("deposit"/"withdraw"), so it’s safe, but see **Improvements** below for a 1‑line fix to guarantee termination.

### 4.8 Registering a User

```c
void registerUser() {
    if (userCount >= MAX_USERS) { printf("Max users reached.\n"); return; }
    char username[50], password[50];
    printf("Choose a username: ");
    scanf("%s", username);
    while (getchar() != '\n'); // flush leftover input
```

- Refuse if the in‑memory array is full.
- Read a username (no spaces; `%s` stops at whitespace).
- Flush the input buffer to remove trailing newlines.

```c
    for (int i = 0; i < userCount; ++i) {
        if (strcmp(users[i].username, username) == 0) {
            printf("Username already taken...\n");
            return;
        }
    }
```

Ensure the username is unique.

```c
    printf("Choose a password: ");
    scanf("%s", password);
    while (getchar() != '\n');
```

Read password (again, no spaces). For real apps you would hash it—see **Improvements**.

```c
    User u;
    u.id = (userCount == 0) ? 1 : users[userCount - 1].id + 1;
    strncpy(u.username, username, sizeof(u.username) - 1);
    strncpy(u.password, password, sizeof(u.password) - 1);
    u.balance = 0.0;
    users[userCount++] = u;
    saveUsers();
    printf("Registration successful! Your user ID: %d\n", u.id);
}
```

- Auto‑assign an ID (1 for the first, then lastID+1).
- Copy strings into the struct.
- Start with 0 balance.
- Save the whole users list to file.

### 4.9 Login

```c
int login() {
    char username[50], password[50];
    printf("Username: "); scanf("%s", username); while (getchar() != '\n');
    printf("Password: "); scanf("%s", password); while (getchar() != '\n');
    for (int i = 0; i < userCount; ++i) {
        if (strcmp(users[i].username, username) == 0 && strcmp(users[i].password, password) == 0) {
            loggedInUserIndex = i;
            printf("Login successful. Welcome, %s!\n", users[i].username);
            return 1;
        }
    }
    printf("Login failed...\n");
    return 0;
}
```

Check username/password pair. If matched, record which array index is logged in.

### 4.10 Deposit

```c
void deposit() {
    if (loggedInUserIndex < 0) return; // must be logged in
    double amount;
    printf("Enter deposit amount: ");
    if (scanf("%lf", &amount) != 1 || amount <= 0) {
        while (getchar() != '\n');
        printf("Invalid amount.\n");
        return;
    }
    while (getchar() != '\n');
    users[loggedInUserIndex].balance += amount;
    saveUsers();
    addStatement(users[loggedInUserIndex].id, "deposit", amount);
    printf("Deposited %.2f successfully. New balance: %.2f\n", amount, users[loggedInUserIndex].balance);
}
```

Validate amount, update balance, save to file, and record a statement.

### 4.11 Withdraw

```c
void withdraw() {
    if (loggedInUserIndex < 0) return;
    double amount;
    printf("Enter withdraw amount: ");
    if (scanf("%lf", &amount) != 1 || amount <= 0) { /* flush + error */ }
    while (getchar() != '\n');
    if (users[loggedInUserIndex].balance < amount) {
        printf("Insufficient balance...\n");
        return;
    }
    users[loggedInUserIndex].balance -= amount;
    saveUsers();
    addStatement(users[loggedInUserIndex].id, "withdraw", amount);
    printf("Withdrawn %.2f successfully. New balance: %.2f\n", amount, users[loggedInUserIndex].balance);
}
```

Reject negative/zero amounts and prevent overdraft.

### 4.12 Balance Check

```c
void checkBalance() {
    if (loggedInUserIndex < 0) return;
    printf("Current balance: $%.2f\n", users[loggedInUserIndex].balance);
}
```

Just prints the current user’s balance.

### 4.13 Statement (Table)

```c
void generateStatement() {
    if (loggedInUserIndex < 0) return;
    int uid = users[loggedInUserIndex].id;
    printf("\nTransaction Statement for %s\n", users[loggedInUserIndex].username);
    printf("----------------------------------------------\n");
    printf("| %-8s | %-10s | %-10s | %-8s |\n", "Type", "Amount", "Date", "Time");
    printf("----------------------------------------------\n");
    int found = 0;
    for (int i = 0; i < statementCount; ++i) {
        if (statements[i].userId == uid) {
            printf("| %-8s | $%9.2f | %-10s | %-8s |\n",
                   statements[i].type,
                   statements[i].amount,
                   statements[i].date,
                   statements[i].time);
            found = 1;
        }
    }
    if (!found) {
        printf("| %-36s |\n", " No transactions found ");
    }
    printf("----------------------------------------------\n");
}
```

Filters in‑memory statements for the current `userId` and prints a pretty table.

### 4.14 UI Helpers

```c
void print_banner() { /* draws a fancy header using ANSI + Unicode box chars */ }
```

```c
void print_menu(int logged_in) {
    if (logged_in) {
        // options 3..8
    } else {
        // options 1,2,8
    }
}
```

Prints different menus depending on whether a user is logged in.

### 4.15 `main` Function (Program Flow)

```c
int main() {
    loadUsers();
    loadStatements();
    print_banner();

    int choice; int running = 1;
    while (running) {
        print_menu(loggedInUserIndex >= 0);
        printf("Enter your choice: ");
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n'); // flush invalid input
            printf("Invalid input! Please enter a number.\n");
            continue;
        }
        while (getchar() != '\n'); // clear buffer so next scanf is clean

        int logged_in = (loggedInUserIndex >= 0);
        if (logged_in) {
            switch (choice) {
                case 3: deposit(); break;
                case 4: withdraw(); break;
                case 5: checkBalance(); break;
                case 6: generateStatement(); break;
                case 7: loggedInUserIndex = -1; printf("Logged out successfully!\n"); break;
                case 8: running = 0; break;
                default: printf("Invalid choice.\n"); break;
            }
        } else {
            switch (choice) {
                case 1: registerUser(); break;
                case 2: login(); break; // sets loggedInUserIndex inside
                case 8: running = 0; break;
                default: printf("Invalid choice.\n"); break;
            }
        }
        if (running) printf("\n");
    }
    saveUsers();
    saveStatements();
    printf("Thank you for using the banking system! Goodbye!\n");
    return 0;
}
```

- Load data from files into memory.
- Show the banner and repeatedly print a menu.
- Read the user’s choice, handle bad input, and call the correct function.
- On exit, save both users and statements one last time and say goodbye.

---

## 5) Program Flow (short version)

1. **Startup:** load `users.json` and `statements.json` into arrays.
2. **Menu:** if no one logged in ⇒ show Register/Login/Exit; otherwise show Deposit/Withdraw/Balance/Statement/Logout/Exit.
3. **Actions:** deposit/withdraw update balance and append a `Statement`.
4. **Save:** changes are saved to disk after each action and again at shutdown.

---

## 6) Input rules & validation

- All text inputs use `scanf("%s", ...)` ⇒ **no spaces** allowed in username/password.
- Numbers are checked (`amount > 0`).
- Withdraw checks **insufficient funds**.
- After each `scanf`, the code flushes the buffer with `while(getchar()!='\n');` to avoid leftover characters breaking the next input.

---

## 7) Known limitations (and why)

This is a learning project, so some choices are simplified:

1. **JSON parsing is “pattern‑based”**: `sscanf` expects lines to look exactly like the sample. If spacing/ordering changes, parse may fail silently.
2. **Plaintext passwords**: good enough for demo; not secure for real apps.
3. **No file locking**: if two program instances run at once, data could conflict.
4. **Fixed maximum sizes**: `MAX_USERS` and `MAX_STATEMENTS` bound memory usage but limit capacity.
5. **`strncpy` null‑termination**: by default not guaranteed; safe here because short strings, but should be fixed.
6. **`scanf("%s")`** doesn’t prevent long input; could overflow. Should limit width or use `fgets`.

> These are **teachable** trade‑offs: the code stays readable for beginners, while we know where to improve for production.

---

## 8) Improvements & quick fixes (recommended before submission)

You said we may use third‑party libs for JSON. Here are two levels of improvements—**Minimal Fixes** (no libraries) and **Library‑based JSON**.

### 8.1 Minimal fixes (1–5 lines each)

1. **Force null termination after `strncpy`**

```c
strncpy(dest, src, sizeof(dest) - 1);
dest[sizeof(dest) - 1] = '\0';
```

Apply to: `addStatement` (for `type`), `registerUser` (for `username` and `password`).

2. **Harden input reading**

```c
scanf("%49s", username); // prevents overflow into username[50]
scanf("%49s", password);
```

3. **Guard negative balances by type**
   Already done for withdraw; ensure deposits are positive (already done).

4. **Atomic writes (basic)**
   Write to a temp file and rename, to avoid corrupt files if the program crashes mid‑write.

### 8.2 Use a JSON library (safer & flexible)

Two small, popular single‑file options:

- **cJSON** (easy to use)
- **JSMN** (very tiny, token stream)

**Why use a library?**

- No need to match exact spacing/format
- Proper string escaping, numbers, arrays
- Easier to extend (add fields later)

**Example idea with cJSON (pseudo‑code outline):**

```c
// Parse users.json
cJSON *root = cJSON_Parse(file_contents);
int n = cJSON_GetArraySize(root);
for (int i = 0; i < n && i < MAX_USERS; i++) {
  cJSON *u = cJSON_GetArrayItem(root, i);
  users[i].id = cJSON_GetObjectItem(u, "id")->valueint;
  const char *name = cJSON_GetObjectItem(u, "username")->valuestring;
  const char *pass = cJSON_GetObjectItem(u, "password")->valuestring;
  users[i].balance = cJSON_GetObjectItem(u, "balance")->valuedouble;
  strncpy(users[i].username, name, sizeof(users[i].username)-1);
  users[i].username[sizeof(users[i].username)-1] = '\0';
  // same for password
}
```

> You’d add `cJSON.c` to your project and `#include "cJSON.h"`. Compile both files together: `gcc bank.c cJSON.c -o bank`.

**If you want, I can provide a ready‑to‑drop‑in cJSON loader/saver for `User` and `Statement`.**

---

## 9) Frequently asked questions (FAQ)

**Q1. Why do we flush input with `while(getchar()!='\n');`?**
Because `scanf` leaves the newline in the buffer. If we don’t remove it, the next `scanf` might read an empty string or skip input.

**Q2. Why keep arrays in memory if we have files?**
Arrays are fast and simple while the app runs. Files are for persistence across runs. On startup we load; during the session we modify arrays; on actions or exit we save.

**Q3. Why not use linked lists or dynamic arrays?**
Fixed arrays are simpler for beginners. In production you might use resizable vectors or linked lists.

**Q4. Why store passwords in plaintext?**
For simplicity only. Real systems must hash with a salt (e.g., bcrypt/argon2).

**Q5. What happens if files don’t exist on first run?**
`fopen(..., "r")` fails ⇒ we set counts to `0`. Files will be created on the first `saveUsers()` or `saveStatements()`.

---

## 10) Troubleshooting

- **Numbers not accepted / stuck input**: Type numbers like `100` or `100.50`. If you typed letters accidentally, the app will say invalid input and re‑print the menu.
- **Statement table empty**: Make sure you are logged in and have actually deposited/withdrawn.
- **Garbled colors on Windows CMD**: Try PowerShell or Windows Terminal, or remove ANSI codes by setting them to `""`.

---

## 11) Suggested “Fix Pack” you can mention in your submission

To demonstrate awareness of robustness, add these tiny patches:

```c
// After every strncpy(...)
field[sizeof(field)-1] = '\0';

// Safer scanf sizes
scanf("%49s", username);
scanf("%49s", password);

// In addStatement(), also null-terminate type explicitly
strncpy(statements[statementCount].type, type, sizeof(statements[statementCount].type)-1);
statements[statementCount].type[sizeof(statements[statementCount].type)-1] = '\0';
```

Optionally, replace parsing with cJSON to avoid brittle `sscanf` formats.

---

## 12) What to say in your viva / report (summary)

- **Architecture**: Single C file; uses structs `User` and `Statement`; arrays in memory; data persisted to JSON‑like text files.
- **Control Flow**: Load → Menu loop → Actions → Save → Exit.
- **I/O**: `scanf/printf` for console; `fopen/fgets/fprintf` for files.
- **Validation**: Prevent overdraft, positive amounts only; basic username uniqueness check.
- **UX**: Colored menus and a nicely formatted statement table.
- **Limitations & Improvements**: Plaintext passwords, brittle parsing; propose cJSON, hashing, input hardening, and atomic writes.

---

## 13) Appendix: Quick pseudo‑UML (text)

```
[main]
  ├─ loadUsers()
  ├─ loadStatements()
  ├─ while(running)
  │    ├─ print_menu()
  │    ├─ read choice
  │    ├─ if logged_in
  │    │    ├─ deposit()/withdraw()/checkBalance()/generateStatement()/logout
  │    └─ else
  │         ├─ registerUser()/login()/exit
  ├─ saveUsers()
  └─ saveStatements()
```

---

## 14) Final Notes

- The code is intentionally readable for beginners.
- You can safely **submit as is**, but mention the **Fix Pack** and the **possible switch to cJSON** as future work to show professional awareness.
- If you want me to produce a **polished PDF** of this documentation or embed **cJSON‑based loaders/savers** directly into your code, say the word and I’ll generate them right away.
