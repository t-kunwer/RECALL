# Recall

**A simple command-line note manager built entirely in C.**

Recall lets you manage your notes directly from the terminal. No complicated interface, no unnecessary features, just a lightweight tool that keeps your notes organised and accessible.

## Live demo

The browser demo is available at **[https://t-kunwer.github.io/RECALL/](https://t-kunwer.github.io/RECALL/)**.

## Features

- **Add notes** – Create and save new notes.
- **View notes** – Browse your saved notes.
- **Edit notes** – Update existing notes.
- **Delete notes** – Remove notes you no longer need.
- **Search** – Find notes using keywords.
- **Categories** – Keep notes organised.
- **Star notes** – Mark important notes for quick access.
- **Local storage** – Your notes stay saved between sessions.

## Built With

- C
- Standard C Libraries
- GCC / MinGW

No external libraries or dependencies are required.

## Getting Started

### 1. Clone the repository

```bash
git clone <your-repository-url>
cd Recall
```

### 2. Compile the program

Using GCC:

```bash
gcc recall.c -o recall
```

On Windows with MinGW:

```bash
gcc recall.c -o recall.exe
```

### 3. Run Recall

On Linux/macOS:

```bash
./recall
```

On Windows:

```bash
recall.exe
```

## Data Storage

Recall stores notes locally on your system. By default, the database file is saved as `.recall.db` in your home directory.

You can also set a custom file location using the `RECALL_FILE` environment variable.

## Project Goal

The goal behind Recall was to build something useful using only C while getting hands-on experience with file handling, dynamic memory allocation, structures, and basic data management.

## License

This project is open source.


<img width="803" height="561" alt="Screenshot 2026-12-28 182435" src="https://github.com/user-attachments/assets/955d0510-1f28-4311-bfe3-d903706a4b44" />

