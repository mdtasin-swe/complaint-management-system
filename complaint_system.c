/*
 * ====================================
 *  COMPLAINT MANAGEMENT SYSTEM
 *  Course  : SE 133 - Software Development Capstone Project
 *  Group   : 03
 *  Language: C (console based)
 * ====================================
 *
 *  Data is stored in 3 binary files:
 *     users.bin       -> all registered users and admins
 *     complaints.bin  -> all complaints
 *     status.bin      -> history of every status change (with remarks)
 *
 *  Default admin account (created automatically on first run):
 *     username: admin      password: admin123
 */
 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
 
#define USERS_FILE      "users.bin"
#define COMPLAINTS_FILE "complaints.bin"
#define STATUS_FILE     "status.bin"
#define TEMP_FILE       "temp.bin"
#define MAX_IDS         1000
 
/* ------------------------------------
 *  STRUCTURES
 * ------------------------------------ */
 
/* One account (user or admin) */
typedef struct
{
    char username[30];
    char password[30];
    char role[10];          /* "user" or "admin" */
    char reg_date[20];      /* date and time of registration */
} User;
 
/* One complaint */
typedef struct
{
    int  id;                /* unique complaint ID (CMP-001, CMP-002 ...) */
    char username[30];      /* who submitted the complaint */
    char title[80];
    char category[20];
    char description[300];
    char priority[10];      /* Low / Medium / High / Not Set */
    char team[40];          /* assigned resolution team */
    char date[20];          /* submission date */
    char status[20];        /* Pending / In Progress / Resolved / Withdrawn */
    char remarks[200];      /* latest admin remarks */
} Complaint;
 
/* One line of status history */
typedef struct
{
    int  id;                /* complaint ID this log belongs to */
    char status[20];
    char remarks[200];
    char date[20];
    char updated_by[30];
} StatusLog;
 
/* ------------------------------------
 *  SMALL HELPER FUNCTIONS
 * ------------------------------------ */
 
/* Throw away the rest of the current input line. */
void clear_buffer()
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
    {
    }
}
 
/* Read an integer with scanf. Returns -1 if the user typed something else. */
int get_int()
{
    int n;
    int r = scanf("%d", &n);
    if (r == EOF)
    {
        exit(0);
    }
    clear_buffer();
    if (r != 1)
    {
        return -1;
    }
    return n;
}
 
/* Read a complaint ID. It accepts 3, CMP-003 or cmp003.
   Returns -1 if the input is not a valid ID. */
int get_complaint_id()
{
    char text[30];
    char *p;
    int i;
 
    if (scanf(" %29[^\n]", text) == EOF)
    {
        exit(0);
    }
    clear_buffer();
 
    p = text;
    if (strlen(p) >= 3 && tolower((unsigned char)p[0]) == 'c' &&
        tolower((unsigned char)p[1]) == 'm' && tolower((unsigned char)p[2]) == 'p')
    {
        p += 3;
        if (*p == '-')
        {
            p++;
        }
    }
    if (*p == '\0')
    {
        return -1;
    }
    for (i = 0; p[i] != '\0'; i++)
    {
        if (!isdigit((unsigned char)p[i]))
        {
            return -1;
        }
    }
    return atoi(p);
}
 
void print_line()
{
    printf("------------------------------------------------------------\n");
}
 
void press_enter()
{
    printf("\nPress Enter to continue...");
    getchar();
}
 
/* Put the current date and time into out, like 29-11-2026 14:30 */
void get_date(char *out)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(out, 20, "%d-%m-%Y %H:%M", t);
}
 
/* Copy src into dest in lower case (used for searching). */
void to_lower(char *dest, const char *src)
{
    int i;
    for (i = 0; src[i] != '\0'; i++)
    {
        dest[i] = (char)tolower((unsigned char)src[i]);
    }
    dest[i] = '\0';
}
 
/* Username rule: 3 to 20 characters, only letters, digits and underscore. */
int is_valid_username(const char *s)
{
    int i, len = (int)strlen(s);
    if (len < 3 || len > 20)
    {
        return 0;
    }
    for (i = 0; i < len; i++)
    {
        if (!isalnum((unsigned char)s[i]) && s[i] != '_')
        {
            return 0;
        }
    }
    return 1;
}
 
/* Password rule: 4 to 20 characters, no spaces. */
int is_valid_password(const char *s)
{
    int i, len = (int)strlen(s);
    if (len < 4 || len > 20)
    {
        return 0;
    }
    for (i = 0; i < len; i++)
    {
        if (isspace((unsigned char)s[i]))
        {
            return 0;
        }
    }
    return 1;
}
 
/* Ask a yes/no question. Returns 1 for yes, 0 for no. */
int ask_yes_no(const char *question)
{
    char ans;
    printf("%s (y/n): ", question);
    scanf(" %c", &ans);
    clear_buffer();
    return (ans == 'y' || ans == 'Y');
}
 
/* ------------------------------------
 *  USER ACCOUNT FUNCTIONS
 * ------------------------------------ */
 
/* Look for a username in users.bin. Returns 1 if found (and fills out). */
int find_user(const char *name, User *out)
{
    FILE *fp = fopen(USERS_FILE, "rb");
    User u;
    if (fp == NULL)
    {
        return 0;
    }
    while (fread(&u, sizeof(User), 1, fp) == 1)
    {
        if (strcmp(u.username, name) == 0)
        {
            if (out != NULL)
            {
                *out = u;
            }
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}
 
/* On the very first run, create the default admin account. */
void create_default_admin()
{
    FILE *fp = fopen(USERS_FILE, "rb");
    User a;
    if (fp != NULL)
    {
        fclose(fp);
        return;
    }
    memset(&a, 0, sizeof(User));
    strcpy(a.username, "admin");
    strcpy(a.password, "admin123");
    strcpy(a.role, "admin");
    get_date(a.reg_date);
    fp = fopen(USERS_FILE, "wb");
    if (fp != NULL)
    {
        fwrite(&a, sizeof(User), 1, fp);
        fclose(fp);
    }
}
 
/* Overwrite an existing user record (used when the password changes). */
int update_user(const User *u)
{
    FILE *fp = fopen(USERS_FILE, "rb+");
    User t;
    if (fp == NULL)
    {
        return 0;
    }
    while (fread(&t, sizeof(User), 1, fp) == 1)
    {
        if (strcmp(t.username, u->username) == 0)
        {
            fseek(fp, -(long)sizeof(User), SEEK_CUR);
            fwrite(u, sizeof(User), 1, fp);
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}
 
/* Create a new account. role is "user" or "admin". */
void register_account(const char *role)
{
    User u;
    char pass2[30];
    FILE *fp;
 
    memset(&u, 0, sizeof(User));
    printf("\n=== %s Registration ===\n", strcmp(role, "admin") == 0 ? "New Admin" : "User");
 
    printf("Choose a username (3-20 letters, digits or _, no spaces): ");
    scanf(" %29[^\n]", u.username);
    clear_buffer();
    if (!is_valid_username(u.username))
    {
        printf("Invalid username. Use 3-20 letters, digits or underscore, no spaces.\n");
        return;
    }
    if (find_user(u.username, NULL))
    {
        printf("This username is already taken.\n");
        return;
    }
 
    printf("Choose a password (4-20 characters, no spaces): ");
    scanf(" %29[^\n]", u.password);
    clear_buffer();
    if (!is_valid_password(u.password))
    {
        printf("Invalid password. Use 4-20 characters without spaces.\n");
        return;
    }
 
    printf("Confirm password: ");
    scanf(" %29[^\n]", pass2);
    clear_buffer();
    if (strcmp(u.password, pass2) != 0)
    {
        printf("Passwords do not match.\n");
        return;
    }
 
    strcpy(u.role, role);
    get_date(u.reg_date);
 
    fp = fopen(USERS_FILE, "ab");
    if (fp == NULL)
    {
        printf("Error: could not open users file.\n");
        return;
    }
    fwrite(&u, sizeof(User), 1, fp);
    fclose(fp);
    printf("Registration successful! Account '%s' created.\n", u.username);
}
 
/* Ask for username and password. Returns 1 on success and fills logged. */
int login_user(User *logged)
{
    char name[30], pass[30];
    User u;
 
    printf("\n=== Login ===\n");
    printf("Username: ");
    scanf(" %29[^\n]", name);
    clear_buffer();
    printf("Password: ");
    scanf(" %29[^\n]", pass);
    clear_buffer();
 
    if (!find_user(name, &u) || strcmp(u.password, pass) != 0)
    {
        printf("Invalid username or password.\n");
        return 0;
    }
    *logged = u;
    printf("Login successful. Welcome, %s! (Role: %s)\n", u.username, u.role);
    return 1;
}
 
void change_password(const User *current)
{
    char old_pass[30], new_pass[30], new_pass2[30];
    User u;
 
    printf("\n=== Change Password ===\n");
    find_user(current->username, &u);
 
    printf("Current password: ");
    scanf(" %29[^\n]", old_pass);
    clear_buffer();
    if (strcmp(u.password, old_pass) != 0)
    {
        printf("Current password is wrong.\n");
        return;
    }
    printf("New password (4-20 characters, no spaces): ");
    scanf(" %29[^\n]", new_pass);
    clear_buffer();
    if (!is_valid_password(new_pass))
    {
        printf("Invalid password. Use 4-20 characters without spaces.\n");
        return;
    }
    printf("Confirm new password: ");
    scanf(" %29[^\n]", new_pass2);
    clear_buffer();
    if (strcmp(new_pass, new_pass2) != 0)
    {
        printf("Passwords do not match.\n");
        return;
    }
    strcpy(u.password, new_pass);
    if (update_user(&u))
    {
        printf("Password changed successfully.\n");
    }
    else
    {
        printf("Error: could not change the password.\n");
    }
}
 
/* ------------------------------------
 *  COMPLAINT FILE FUNCTIONS (used by many features)
 * ------------------------------------ */
 
/* Next free complaint ID = highest existing ID + 1 */
int next_complaint_id()
{
    FILE *fp = fopen(COMPLAINTS_FILE, "rb");
    Complaint c;
    int max = 0;
    if (fp == NULL)
    {
        return 1;
    }
    while (fread(&c, sizeof(Complaint), 1, fp) == 1)
    {
        if (c.id > max)
        {
            max = c.id;
        }
    }
    fclose(fp);
    return max + 1;
}
 
/* Find a complaint by ID. Returns 1 if found (and fills out). */
int get_complaint(int id, Complaint *out)
{
    FILE *fp = fopen(COMPLAINTS_FILE, "rb");
    Complaint c;
    if (fp == NULL)
    {
        return 0;
    }
    while (fread(&c, sizeof(Complaint), 1, fp) == 1)
    {
        if (c.id == id)
        {
            *out = c;
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}
 
/* Overwrite an existing complaint record (same ID) with new data. */
int save_complaint(const Complaint *c)
{
    FILE *fp = fopen(COMPLAINTS_FILE, "rb+");
    Complaint t;
    if (fp == NULL)
    {
        return 0;
    }
    while (fread(&t, sizeof(Complaint), 1, fp) == 1)
    {
        if (t.id == c->id)
        {
            fseek(fp, -(long)sizeof(Complaint), SEEK_CUR);
            fwrite(c, sizeof(Complaint), 1, fp);
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}
 
/* Add one line to the status history. */
void add_status_log(int id, const char *status, const char *remarks, const char *by)
{
    FILE *fp = fopen(STATUS_FILE, "ab");
    StatusLog log;
    if (fp == NULL)
    {
        return;
    }
    memset(&log, 0, sizeof(StatusLog));
    log.id = id;
    strcpy(log.status, status);
    strcpy(log.remarks, remarks);
    strcpy(log.updated_by, by);
    get_date(log.date);
    fwrite(&log, sizeof(StatusLog), 1, fp);
    fclose(fp);
}
 
/* Remove one complaint and all of its status history from the files. */
void remove_complaint_by_id(int id)
{
    FILE *in, *out;
    Complaint c;
    StatusLog log;
 
    /* 1. rewrite complaints.bin without this complaint */
    in = fopen(COMPLAINTS_FILE, "rb");
    out = fopen(TEMP_FILE, "wb");
    if (in != NULL && out != NULL)
    {
        while (fread(&c, sizeof(Complaint), 1, in) == 1)
        {
            if (c.id != id)
            {
                fwrite(&c, sizeof(Complaint), 1, out);
            }
        }
        fclose(in);
        fclose(out);
        remove(COMPLAINTS_FILE);
        rename(TEMP_FILE, COMPLAINTS_FILE);
    }
    else
    {
        if (in) fclose(in);
        if (out) fclose(out);
    }
 
    /* 2. rewrite status.bin without the history of this complaint */
    in = fopen(STATUS_FILE, "rb");
    out = fopen(TEMP_FILE, "wb");
    if (in != NULL && out != NULL)
    {
        while (fread(&log, sizeof(StatusLog), 1, in) == 1)
        {
            if (log.id != id)
            {
                fwrite(&log, sizeof(StatusLog), 1, out);
            }
        }
        fclose(in);
        fclose(out);
        remove(STATUS_FILE);
        rename(TEMP_FILE, STATUS_FILE);
    }
    else
    {
        if (in) fclose(in);
        if (out) fclose(out);
    }
}
 
/* How many complaints did this user submit? */
int count_user_complaints(const char *username)
{
    FILE *fp = fopen(COMPLAINTS_FILE, "rb");
    Complaint c;
    int count = 0;
    if (fp == NULL)
    {
        return 0;
    }
    while (fread(&c, sizeof(Complaint), 1, fp) == 1)
    {
        if (strcmp(c.username, username) == 0)
        {
            count++;
        }
    }
    fclose(fp);
    return count;
}
 
/* ------------------------------------
 *  DISPLAY FUNCTIONS
 * ------------------------------------ */
 
void print_complaint(const Complaint *c)
{
    print_line();
    printf("Complaint ID  : CMP-%03d\n", c->id);
    printf("Submitted by  : %s   (Date: %s)\n", c->username, c->date);
    printf("Title         : %s\n", c->title);
    printf("Category      : %s\n", c->category);
    printf("Description   : %s\n", c->description);
    printf("Status        : %s\n", c->status);
    printf("Priority      : %s\n", c->priority);
    printf("Assigned Team : %s\n", c->team[0] ? c->team : "Not assigned");
    printf("Remarks       : %s\n", c->remarks[0] ? c->remarks : "None");
}
 
/* Show all complaints. If only_user is not NULL, show only that user's. */
void list_complaints(const char *only_user)
{
    FILE *fp = fopen(COMPLAINTS_FILE, "rb");
    Complaint c;
    int shown = 0;
 
    if (fp != NULL)
    {
        while (fread(&c, sizeof(Complaint), 1, fp) == 1)
        {
            if (only_user == NULL || strcmp(c.username, only_user) == 0)
            {
                print_complaint(&c);
                shown++;
            }
        }
        fclose(fp);
    }
    if (shown == 0)
    {
        printf("\nNo complaints found.\n");
    }
    else
    {
        print_line();
        printf("Total: %d complaint(s)\n", shown);
    }
}
 
/* Let the user pick a category from a numbered list. */
void choose_category(char *out)
{
    const char *cats[5] = {"Academic", "Facilities", "Staff", "IT/Technical", "Other"};
    int i, ch;
    do
    {
        printf("\nSelect category:\n");
        for (i = 0; i < 5; i++)
        {
            printf("  %d. %s\n", i + 1, cats[i]);
        }
        printf("Choice: ");
        ch = get_int();
        if (ch < 1 || ch > 5)
        {
            printf("Invalid choice. Try again.\n");
        }
    } while (ch < 1 || ch > 5);
    strcpy(out, cats[ch - 1]);
}
 
/* ------------------------------------
 *  USER FEATURES
 * ------------------------------------ */
 
void submit_complaint(const User *u)
{
    Complaint c;
    FILE *fp;
 
    memset(&c, 0, sizeof(Complaint));
    printf("\n=== Submit Complaint ===\n");
 
    printf("Title: ");
    scanf(" %79[^\n]", c.title);
    clear_buffer();
 
    choose_category(c.category);
 
    printf("Description: ");
    scanf(" %299[^\n]", c.description);
    clear_buffer();
 
    c.id = next_complaint_id();
    strcpy(c.username, u->username);
    strcpy(c.priority, "Not Set");
    strcpy(c.status, "Pending");
    get_date(c.date);
 
    fp = fopen(COMPLAINTS_FILE, "ab");
    if (fp == NULL)
    {
        printf("Error: could not open complaints file.\n");
        return;
    }
    fwrite(&c, sizeof(Complaint), 1, fp);
    fclose(fp);
 
    add_status_log(c.id, "Pending", "Complaint submitted", u->username);
    printf("\nComplaint submitted successfully! Your Complaint ID is CMP-%03d\n", c.id);
}
 
void track_complaint(const User *u)
{
    Complaint c;
    int id;
 
    printf("\n=== Track Complaint Status ===\n");
    printf("Enter Complaint ID (e.g. CMP-001): ");
    id = get_complaint_id();
    if (!get_complaint(id, &c) || strcmp(c.username, u->username) != 0)
    {
        printf("No complaint with this ID was found in your account.\n");
        return;
    }
    print_complaint(&c);
}
 
void withdraw_complaint(const User *u)
{
    Complaint c;
    int id;
 
    printf("\n=== Withdraw Complaint ===\n");
    printf("Enter Complaint ID to withdraw (e.g. CMP-001): ");
    id = get_complaint_id();
    if (!get_complaint(id, &c) || strcmp(c.username, u->username) != 0)
    {
        printf("No complaint with this ID was found in your account.\n");
        return;
    }
    if (strcmp(c.status, "Pending") != 0)
    {
        printf("Only complaints with status 'Pending' can be withdrawn.\n");
        return;
    }
    if (!ask_yes_no("Are you sure you want to withdraw this complaint?"))
    {
        printf("Cancelled.\n");
        return;
    }
    strcpy(c.status, "Withdrawn");
    save_complaint(&c);
    add_status_log(c.id, "Withdrawn", "Withdrawn by the user", u->username);
    printf("Complaint CMP-%03d has been withdrawn.\n", id);
}
 
/* ------------------------------------
 *  FEATURES SHARED BY USER AND ADMIN
 * ------------------------------------ */
 
/* Search complaints by a keyword in the title or description.
   only_user = NULL means search all complaints (admin). */
void search_complaints(const char *only_user)
{
    FILE *fp;
    Complaint c;
    char key[50], key_low[50], title_low[80], desc_low[300];
    int found = 0;
 
    printf("\n=== Search Complaints ===\n");
    printf("Enter a keyword: ");
    scanf(" %49[^\n]", key);
    clear_buffer();
    to_lower(key_low, key);
 
    fp = fopen(COMPLAINTS_FILE, "rb");
    if (fp != NULL)
    {
        while (fread(&c, sizeof(Complaint), 1, fp) == 1)
        {
            if (only_user != NULL && strcmp(c.username, only_user) != 0)
            {
                continue;
            }
            to_lower(title_low, c.title);
            to_lower(desc_low, c.description);
            if (strstr(title_low, key_low) != NULL || strstr(desc_low, key_low) != NULL)
            {
                print_complaint(&c);
                found++;
            }
        }
        fclose(fp);
    }
    if (found == 0)
    {
        printf("\nNo complaint matches '%s'.\n", key);
    }
    else
    {
        print_line();
        printf("%d complaint(s) found.\n", found);
    }
}
 
/* Show every status change of one complaint.
   only_user = NULL means admin (can see any complaint). */
void view_status_history(const char *only_user)
{
    Complaint c;
    StatusLog log;
    FILE *fp;
    int id, n = 0;
 
    printf("\n=== Status History ===\n");
    printf("Enter Complaint ID: ");
    id = get_complaint_id();
    if (!get_complaint(id, &c) || (only_user != NULL && strcmp(c.username, only_user) != 0))
    {
        printf("Complaint not found.\n");
        return;
    }
 
    printf("\nHistory of CMP-%03d (%s)\n", c.id, c.title);
    print_line();
    fp = fopen(STATUS_FILE, "rb");
    if (fp != NULL)
    {
        while (fread(&log, sizeof(StatusLog), 1, fp) == 1)
        {
            if (log.id == id)
            {
                n++;
                printf("%d. %s | %-11s | by %s\n", n, log.date, log.status, log.updated_by);
                printf("   Remarks: %s\n", log.remarks[0] ? log.remarks : "None");
            }
        }
        fclose(fp);
    }
    if (n == 0)
    {
        printf("No history found.\n");
    }
}
 
/* ------------------------------------
 *  ADMIN FEATURES
 * ------------------------------------ */
 
void update_status(const User *admin)
{
    Complaint c;
    int id, ch;
    const char *st[3] = {"Pending", "In Progress", "Resolved"};
    char remarks[200];
 
    printf("\n=== Update Complaint Status ===\n");
    printf("Enter Complaint ID: ");
    id = get_complaint_id();
    if (!get_complaint(id, &c))
    {
        printf("Complaint not found.\n");
        return;
    }
    if (strcmp(c.status, "Withdrawn") == 0)
    {
        printf("This complaint was withdrawn by the user and cannot be updated.\n");
        return;
    }
 
    printf("Current status: %s\n", c.status);
    printf("1. Pending\n2. In Progress\n3. Resolved\n");
    printf("New status: ");
    ch = get_int();
    if (ch < 1 || ch > 3)
    {
        printf("Invalid choice.\n");
        return;
    }
    printf("Remarks (type - for none): ");
    scanf(" %199[^\n]", remarks);
    clear_buffer();
    if (strcmp(remarks, "-") == 0)
    {
        remarks[0] = '\0';
    }
 
    strcpy(c.status, st[ch - 1]);
    strcpy(c.remarks, remarks);
    save_complaint(&c);
    add_status_log(c.id, c.status, remarks, admin->username);
    printf("Status updated successfully.\n");
}
 
void assign_priority()
{
    Complaint c;
    int id, ch;
    const char *pr[3] = {"Low", "Medium", "High"};
 
    printf("\n=== Assign Priority ===\n");
    printf("Enter Complaint ID: ");
    id = get_complaint_id();
    if (!get_complaint(id, &c))
    {
        printf("Complaint not found.\n");
        return;
    }
    printf("1. Low\n2. Medium\n3. High\n");
    printf("Priority: ");
    ch = get_int();
    if (ch < 1 || ch > 3)
    {
        printf("Invalid choice.\n");
        return;
    }
    strcpy(c.priority, pr[ch - 1]);
    save_complaint(&c);
    printf("Priority of CMP-%03d set to %s.\n", id, pr[ch - 1]);
}
 
void assign_team()
{
    Complaint c;
    int id;
    char team[40];
 
    printf("\n=== Assign Resolution Team ===\n");
    printf("Enter Complaint ID: ");
    id = get_complaint_id();
    if (!get_complaint(id, &c))
    {
        printf("Complaint not found.\n");
        return;
    }
    printf("Team name (e.g. IT Support): ");
    scanf(" %39[^\n]", team);
    clear_buffer();
    strcpy(c.team, team);
    save_complaint(&c);
    printf("Complaint CMP-%03d assigned to team '%s'.\n", id, team);
}
 
void filter_complaints()
{
    FILE *fp;
    Complaint c;
    int ch, s, found = 0;
    char key[20];
    const char *st[4] = {"Pending", "In Progress", "Resolved", "Withdrawn"};
    const char *pr[4] = {"Low", "Medium", "High", "Not Set"};
    const char *field;
 
    printf("\n=== Filter Complaints ===\n");
    printf("1. By Status\n2. By Category\n3. By Priority\n");
    printf("Filter by: ");
    ch = get_int();
 
    if (ch == 1)
    {
        printf("1. Pending\n2. In Progress\n3. Resolved\n4. Withdrawn\n");
        printf("Status: ");
        s = get_int();
        if (s < 1 || s > 4)
        {
            printf("Invalid choice.\n");
            return;
        }
        strcpy(key, st[s - 1]);
    }
    else if (ch == 2)
    {
        choose_category(key);
    }
    else if (ch == 3)
    {
        printf("1. Low\n2. Medium\n3. High\n4. Not Set\n");
        printf("Priority: ");
        s = get_int();
        if (s < 1 || s > 4)
        {
            printf("Invalid choice.\n");
            return;
        }
        strcpy(key, pr[s - 1]);
    }
    else
    {
        printf("Invalid choice.\n");
        return;
    }
 
    fp = fopen(COMPLAINTS_FILE, "rb");
    if (fp != NULL)
    {
        while (fread(&c, sizeof(Complaint), 1, fp) == 1)
        {
            if (ch == 1)
            {
                field = c.status;
            }
            else if (ch == 2)
            {
                field = c.category;
            }
            else
            {
                field = c.priority;
            }
            if (strcmp(field, key) == 0)
            {
                print_complaint(&c);
                found++;
            }
        }
        fclose(fp);
    }
    if (found == 0)
    {
        printf("\nNo complaints match '%s'.\n", key);
    }
    else
    {
        print_line();
        printf("%d complaint(s) found for '%s'.\n", found, key);
    }
}
 
void delete_complaint()
{
    Complaint c;
    int id;
 
    printf("\n=== Delete Complaint ===\n");
    printf("Enter Complaint ID to delete (e.g. CMP-001): ");
    id = get_complaint_id();
    if (!get_complaint(id, &c))
    {
        printf("Complaint not found.\n");
        return;
    }
    print_complaint(&c);
    if (!ask_yes_no("Are you sure you want to delete this complaint?"))
    {
        printf("Delete cancelled.\n");
        return;
    }
    remove_complaint_by_id(id);
    printf("Complaint deleted successfully.\n");
}
 
/* Count complaints by status, category and priority. */
void summary_report()
{
    FILE *fp = fopen(COMPLAINTS_FILE, "rb");
    Complaint c;
    const char *st[4] = {"Pending", "In Progress", "Resolved", "Withdrawn"};
    const char *cat[5] = {"Academic", "Facilities", "Staff", "IT/Technical", "Other"};
    const char *pr[4] = {"High", "Medium", "Low", "Not Set"};
    int st_count[4] = {0, 0, 0, 0};
    int cat_count[5] = {0, 0, 0, 0, 0};
    int pr_count[4] = {0, 0, 0, 0};
    int total = 0, i;
 
    printf("\n=== Complaint Summary Report ===\n");
    if (fp != NULL)
    {
        while (fread(&c, sizeof(Complaint), 1, fp) == 1)
        {
            total++;
            for (i = 0; i < 4; i++)
            {
                if (strcmp(c.status, st[i]) == 0) st_count[i]++;
                if (strcmp(c.priority, pr[i]) == 0) pr_count[i]++;
            }
            for (i = 0; i < 5; i++)
            {
                if (strcmp(c.category, cat[i]) == 0) cat_count[i]++;
            }
        }
        fclose(fp);
    }
 
    print_line();
    printf("Total complaints: %d\n", total);
    print_line();
    printf("By Status:\n");
    for (i = 0; i < 4; i++)
    {
        printf("  %-14s : %d\n", st[i], st_count[i]);
    }
    printf("By Category:\n");
    for (i = 0; i < 5; i++)
    {
        printf("  %-14s : %d\n", cat[i], cat_count[i]);
    }
    printf("By Priority:\n");
    for (i = 0; i < 4; i++)
    {
        printf("  %-14s : %d\n", pr[i], pr_count[i]);
    }
}
 
/* ------------------------------------
 *  ADMIN: MANAGE USERS
 * ------------------------------------ */
 
void view_all_users()
{
    FILE *fp = fopen(USERS_FILE, "rb");
    User u;
    int n = 0;
 
    printf("\n=== All Registered Users ===\n");
    if (fp == NULL)
    {
        printf("No users found.\n");
        return;
    }
    print_line();
    printf("%-4s %-20s %-7s %-17s %s\n", "No.", "Username", "Role", "Registered", "Complaints");
    print_line();
    while (fread(&u, sizeof(User), 1, fp) == 1)
    {
        n++;
        printf("%-4d %-20s %-7s %-17s %d\n", n, u.username, u.role, u.reg_date,
               count_user_complaints(u.username));
    }
    fclose(fp);
    print_line();
    printf("Total accounts: %d\n", n);
}
 
void delete_user()
{
    char name[30];
    User u;
    FILE *in, *out;
    Complaint c;
    int ids[MAX_IDS];
    int count = 0, i;
 
    printf("\n=== Delete User ===\n");
    printf("Username to delete: ");
    scanf(" %29[^\n]", name);
    clear_buffer();
 
    if (!find_user(name, &u))
    {
        printf("User not found.\n");
        return;
    }
    if (strcmp(u.role, "admin") == 0)
    {
        printf("Admin accounts cannot be deleted.\n");
        return;
    }
    if (!ask_yes_no("This also deletes all complaints of this user. Continue?"))
    {
        printf("Cancelled.\n");
        return;
    }
 
    /* 1. find the IDs of this user's complaints */
    in = fopen(COMPLAINTS_FILE, "rb");
    if (in != NULL)
    {
        while (fread(&c, sizeof(Complaint), 1, in) == 1 && count < MAX_IDS)
        {
            if (strcmp(c.username, name) == 0)
            {
                ids[count++] = c.id;
            }
        }
        fclose(in);
    }
    /* 2. delete those complaints (and their history) */
    for (i = 0; i < count; i++)
    {
        remove_complaint_by_id(ids[i]);
    }
 
    /* 3. rewrite users.bin without this user */
    in = fopen(USERS_FILE, "rb");
    out = fopen(TEMP_FILE, "wb");
    if (in != NULL && out != NULL)
    {
        while (fread(&u, sizeof(User), 1, in) == 1)
        {
            if (strcmp(u.username, name) != 0)
            {
                fwrite(&u, sizeof(User), 1, out);
            }
        }
        fclose(in);
        fclose(out);
        remove(USERS_FILE);
        rename(TEMP_FILE, USERS_FILE);
        printf("User '%s' and %d complaint(s) deleted.\n", name, count);
    }
    else
    {
        if (in) fclose(in);
        if (out) fclose(out);
        printf("Error: could not update the users file.\n");
    }
}
 
void manage_users()
{
    int ch;
    do
    {
        printf("\n=== Manage Users ===\n");
        printf("1. View all users\n");
        printf("2. Add a new admin\n");
        printf("3. Delete a user\n");
        printf("0. Back\n");
        printf("Choice: ");
        ch = get_int();
 
        switch (ch)
        {
        case 1: view_all_users(); break;
        case 2: register_account("admin"); break;
        case 3: delete_user(); break;
        case 0: break;
        default: printf("Invalid choice. Please try again.\n");
        }
    } while (ch != 0);
}
 
/* ------------------------------------
 *  MENUS
 * ------------------------------------ */
 
void user_menu(const User *u)
{
    int ch;
    do
    {
        printf("\n========== USER MENU (%s) ==========\n", u->username);
        printf("1. Submit Complaint\n");
        printf("2. View My Complaints\n");
        printf("3. Track Complaint Status\n");
        printf("4. View Status History\n");
        printf("5. Search My Complaints\n");
        printf("6. Withdraw Complaint\n");
        printf("7. Change Password\n");
        printf("0. Log Out\n");
        printf("Choice: ");
        ch = get_int();
 
        switch (ch)
        {
        case 1: submit_complaint(u); break;
        case 2:
            printf("\n=== My Complaints ===\n");
            list_complaints(u->username);
            break;
        case 3: track_complaint(u); break;
        case 4: view_status_history(u->username); break;
        case 5: search_complaints(u->username); break;
        case 6: withdraw_complaint(u); break;
        case 7: change_password(u); break;
        case 0: printf("Logged out successfully.\n"); break;
        default: printf("Invalid choice. Please try again.\n");
        }
        if (ch != 0)
        {
            press_enter();
        }
    } while (ch != 0);
}
 
void admin_menu(const User *u)
{
    int ch;
    do
    {
        printf("\n========== ADMIN MENU (%s) ==========\n", u->username);
        printf("1.  View All Complaints\n");
        printf("2.  Update Status & Remarks\n");
        printf("3.  Assign Priority\n");
        printf("4.  Assign Resolution Team\n");
        printf("5.  Filter Complaints\n");
        printf("6.  Search Complaints\n");
        printf("7.  View Status History\n");
        printf("8.  Delete Complaint\n");
        printf("9.  Summary Report\n");
        printf("10. Manage Users\n");
        printf("11. Change Password\n");
        printf("0.  Log Out\n");
        printf("Choice: ");
        ch = get_int();
 
        switch (ch)
        {
        case 1:
            printf("\n=== All Complaints ===\n");
            list_complaints(NULL);
            break;
        case 2: update_status(u); break;
        case 3: assign_priority(); break;
        case 4: assign_team(); break;
        case 5: filter_complaints(); break;
        case 6: search_complaints(NULL); break;
        case 7: view_status_history(NULL); break;
        case 8: delete_complaint(); break;
        case 9: summary_report(); break;
        case 10: manage_users(); break;
        case 11: change_password(u); break;
        case 0: printf("Logged out successfully.\n"); break;
        default: printf("Invalid choice. Please try again.\n");
        }
        if (ch != 0 && ch != 10)
        {
            press_enter();
        }
    } while (ch != 0);
}
 
/* ------------------------------------
 *  MAIN
 * ------------------------------------ */
 
int main()
{
    int ch;
    User current;
 
    create_default_admin();
 
    do
    {
        printf("\n****************************************\n");
        printf("*     COMPLAINT MANAGEMENT SYSTEM      *\n");
        printf("****************************************\n");
        printf("1. Register\n");
        printf("2. Login\n");
        printf("0. Exit\n");
        printf("Choice: ");
        ch = get_int();
 
        if (ch == 1)
        {
            register_account("user");
        }
        else if (ch == 2)
        {
            if (login_user(&current))
            {
                if (strcmp(current.role, "admin") == 0)
                {
                    admin_menu(&current);
                }
                else
                {
                    user_menu(&current);
                }
            }
        }
        else if (ch == 0)
        {
            printf("Thank you for using the system. Goodbye!\n");
        }
        else
        {
            printf("Invalid choice. Please try again.\n");
        }
    } while (ch != 0);
 
    return 0;
}


