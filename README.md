# Complaint Management System

A console-based Complaint Management System built in C. Users can submit and track complaints, and admins can review, prioritize and resolve them, all from a simple text menu. All data is saved to files, so nothing is lost when the program closes.

## Features

**User**
- Register and log in
- Submit a complaint (title, category, description) and get a unique ID like `CMP-001`
- View your complaints and track one by its ID
- Search your complaints by keyword
- View the status history of a complaint
- Withdraw a complaint while it is still Pending
- Change password

**Admin**
- View all complaints
- Update status (Pending, In Progress, Resolved) with remarks
- Set priority and assign a resolution team
- Filter complaints by status, category or priority, and search by keyword
- View the status history and delete a complaint
- See a summary report (counts by status, category and priority)
- Manage users: view all users, add a new admin, delete a user
- Change password

**General**
- Data saved to binary files and loaded again on the next run
- Input validation for menu choices, complaint IDs, usernames and passwords

## Built With

- C
- Code::Blocks (GCC compiler)

## How to Run

**Using Code::Blocks**
1. Download or clone this repository.
2. Open `complaint_system.c` in Code::Blocks.
3. Press `F9` to build and run.

**Using GCC from the terminal**
```
gcc complaint_system.c -o complaint-system
./complaint-system
```
On Windows, run `complaint-system.exe` instead.

## Default Admin Account

On the first run, an admin account is created automatically:

| Username | Password   |
|----------|------------|
| `admin`  | `admin123` |

Log in as `admin`, then use **Change Password** to set your own password. Other users can sign up from the main menu with **Register**.

## Data Files

The program creates these files in the folder where you run it:

- `users.bin` for all accounts
- `complaints.bin` for all complaints
- `status.bin` for the history of every status change

Delete them to start again with empty data.

## Limitations

- Console only, no graphical interface
- Passwords are stored without encryption
- Data is stored locally on one computer

## About

Developed as a project for the Software Development Capstone Project (SE133) course at Daffodil International University.

## Author

Md Tasin, Software Engineering student
GitHub: [mdtasin-swe](https://github.com/mdtasin-swe)
